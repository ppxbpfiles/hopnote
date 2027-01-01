#define COBJMACROS
#include "export_pdf.h"
#include <wincodec.h>
#include <objbase.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* A4 at 120 DPI: 210mm x 297mm -> 992 x 1403 px (595.28 x 841.89 pt) */
#define PDF_A4_W_PX   992
#define PDF_A4_H_PX   1403
#define PDF_A4_W_PT   595.28
#define PDF_A4_H_PT   841.89
#define PDF_MARGIN_X  52
#define PDF_HEADER_H  44
#define PDF_FOOTER_H  42

typedef struct PdfPageImg {
    unsigned char *jpeg;
    size_t         jpeg_len;
    int            w;
    int            h;
} PdfPageImg;

typedef struct PdfOutlineNode {
    wchar_t               *title;
    int                    dest_page; /* 0-based PDF page index */
    struct PdfOutlineNode *parent;
    struct PdfOutlineNode *first_child;
    struct PdfOutlineNode *last_child;
    struct PdfOutlineNode *next_sibling;
    struct PdfOutlineNode *prev_sibling;
    int                    obj_id;
    int                    descendant_cnt;
} PdfOutlineNode;

typedef struct PdfBuf {
    unsigned char *data;
    size_t         len;
    size_t         cap;
} PdfBuf;

static void pbuf_append(PdfBuf *b, const void *src, size_t n)
{
    if (n == 0) return;
    if (b->len + n > b->cap) {
        size_t nc = b->cap ? b->cap * 2 : 65536;
        while (nc < b->len + n) nc *= 2;
        unsigned char *nd = (unsigned char *)realloc(b->data, nc);
        if (!nd) return;
        b->data = nd;
        b->cap = nc;
    }
    memcpy(b->data + b->len, src, n);
    b->len += n;
}

static void pbuf_puts(PdfBuf *b, const char *s)
{
    pbuf_append(b, s, strlen(s));
}

static void pbuf_put_utf16be_hex(PdfBuf *b, const wchar_t *ws)
{
    char hex[8];
    pbuf_puts(b, "<FEFF");
    if (ws) {
        while (*ws) {
            unsigned int ch = (unsigned int)(unsigned short)(*ws++);
            _snprintf(hex, sizeof(hex), "%04X", ch);
            pbuf_puts(b, hex);
        }
    }
    pbuf_puts(b, ">");
}

/* Encode top-down 24-bit BGR DIB pixels to JPEG using Windows Imaging Component (WIC) */
static int encode_bgr_to_jpeg(IWICImagingFactory *fac, const unsigned char *bgr,
                              int w, int h, int stride,
                              unsigned char **out_buf, size_t *out_len)
{
    IStream *stream = NULL;
    IWICBitmapEncoder *enc = NULL;
    IWICBitmapFrameEncode *frame = NULL;
    IPropertyBag2 *props = NULL;
    WICPixelFormatGUID fmt = GUID_WICPixelFormat24bppBGR;
    HRESULT hr;
    STATSTG stat;
    LARGE_INTEGER zero = {0};
    ULONG read_bytes = 0;

    *out_buf = NULL;
    *out_len = 0;
    if (!fac || !bgr || w <= 0 || h <= 0) return 0;

    hr = CreateStreamOnHGlobal(NULL, TRUE, &stream);
    if (FAILED(hr) || !stream) return 0;

    hr = IWICImagingFactory_CreateEncoder(fac, &GUID_ContainerFormatJpeg, NULL, &enc);
    if (FAILED(hr) || !enc) { IStream_Release(stream); return 0; }

    hr = IWICBitmapEncoder_Initialize(enc, stream, WICBitmapEncoderNoCache);
    if (SUCCEEDED(hr))
        hr = IWICBitmapEncoder_CreateNewFrame(enc, &frame, &props);
    if (SUCCEEDED(hr) && props) {
        PROPBAG2 opt;
        VARIANT val;
        memset(&opt, 0, sizeof(opt));
        opt.pstrName = (LPOLESTR)L"ImageQuality";
        VariantInit(&val);
        val.vt = VT_R4;
        val.fltVal = 0.88f;
        IPropertyBag2_Write(props, 1, &opt, &val);
    }
    if (SUCCEEDED(hr))
        hr = IWICBitmapFrameEncode_Initialize(frame, props);
    if (SUCCEEDED(hr))
        hr = IWICBitmapFrameEncode_SetSize(frame, (UINT)w, (UINT)h);
    if (SUCCEEDED(hr))
        hr = IWICBitmapFrameEncode_SetPixelFormat(frame, &fmt);
    if (SUCCEEDED(hr))
        hr = IWICBitmapFrameEncode_WritePixels(frame, (UINT)h, (UINT)stride, (UINT)(stride * h), (BYTE *)bgr);
    if (SUCCEEDED(hr))
        hr = IWICBitmapFrameEncode_Commit(frame);
    if (SUCCEEDED(hr))
        hr = IWICBitmapEncoder_Commit(enc);

    if (SUCCEEDED(hr) && SUCCEEDED(IStream_Stat(stream, &stat, STATFLAG_NONAME))) {
        size_t sz = (size_t)stat.cbSize.QuadPart;
        if (sz > 0) {
            unsigned char *buf = (unsigned char *)malloc(sz);
            if (buf) {
                IStream_Seek(stream, zero, STREAM_SEEK_SET, NULL);
                if (SUCCEEDED(IStream_Read(stream, buf, (ULONG)sz, &read_bytes)) && read_bytes > 0) {
                    *out_buf = buf;
                    *out_len = (size_t)read_bytes;
                } else {
                    free(buf);
                }
            }
        }
    }

    if (props) IPropertyBag2_Release(props);
    if (frame) IWICBitmapFrameEncode_Release(frame);
    if (enc)   IWICBitmapEncoder_Release(enc);
    if (stream) IStream_Release(stream);
    return (*out_buf != NULL && *out_len > 0) ? 1 : 0;
}

static PdfOutlineNode *ol_new(const wchar_t *title, int dest_page)
{
    PdfOutlineNode *n = (PdfOutlineNode *)calloc(1, sizeof(PdfOutlineNode));
    if (!n) return NULL;
    n->title = _wcsdup(title ? title : L"");
    n->dest_page = dest_page;
    return n;
}

static PdfOutlineNode *ol_add_child(PdfOutlineNode *parent, const wchar_t *title, int dest_page)
{
    PdfOutlineNode *c = ol_new(title, dest_page);
    if (!c) return NULL;
    c->parent = parent;
    if (!parent->first_child) {
        parent->first_child = parent->last_child = c;
    } else {
        c->prev_sibling = parent->last_child;
        parent->last_child->next_sibling = c;
        parent->last_child = c;
    }
    return c;
}

static PdfOutlineNode *ol_find_child(PdfOutlineNode *parent, const wchar_t *title)
{
    PdfOutlineNode *c = parent ? parent->first_child : NULL;
    while (c) {
        if (c->title && _wcsicmp(c->title, title) == 0)
            return c;
        c = c->next_sibling;
    }
    return NULL;
}

static void ol_free(PdfOutlineNode *n)
{
    PdfOutlineNode *c;
    if (!n) return;
    c = n->first_child;
    while (c) {
        PdfOutlineNode *nx = c->next_sibling;
        ol_free(c);
        c = nx;
    }
    free(n->title);
    free(n);
}

static int ol_assign_ids(PdfOutlineNode *n, int *next_id)
{
    PdfOutlineNode *c;
    int cnt = 0;
    n->obj_id = (*next_id)++;
    for (c = n->first_child; c; c = c->next_sibling) {
        cnt += 1 + ol_assign_ids(c, next_id);
    }
    n->descendant_cnt = cnt;
    return cnt;
}

static void draw_page_chrome(HDC hdc, const CsRenderCtx *rc, const wchar_t *proj_name,
                             const wchar_t *page_title, int page_no, int total_pages)
{
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(215, 220, 228));
    HGDIOBJ op = SelectObject(hdc, pen);
    RECT rh = { PDF_MARGIN_X, 14, PDF_A4_W_PX - PDF_MARGIN_X, PDF_HEADER_H - 6 };
    RECT rf = { PDF_MARGIN_X, PDF_A4_H_PX - PDF_FOOTER_H + 8, PDF_A4_W_PX - PDF_MARGIN_X, PDF_A4_H_PX - 12 };
    wchar_t fbuf[256];

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, rc->f_small);
    SetTextColor(hdc, RGB(110, 118, 130));
    if (page_title && page_title[0]) {
        DrawTextW(hdc, page_title, -1, &rh, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    MoveToEx(hdc, PDF_MARGIN_X, PDF_HEADER_H - 2, NULL);
    LineTo(hdc, PDF_A4_W_PX - PDF_MARGIN_X, PDF_HEADER_H - 2);

    MoveToEx(hdc, PDF_MARGIN_X, PDF_A4_H_PX - PDF_FOOTER_H + 2, NULL);
    LineTo(hdc, PDF_A4_W_PX - PDF_MARGIN_X, PDF_A4_H_PX - PDF_FOOTER_H + 2);

    if (total_pages > 0)
        _snwprintf(fbuf, 255, L"%ls   \u2014   %d / %d", proj_name ? proj_name : L"HopNote", page_no, total_pages);
    else
        _snwprintf(fbuf, 255, L"%ls   \u2014   p. %d", proj_name ? proj_name : L"HopNote", page_no);
    fbuf[255] = L'\0';
    DrawTextW(hdc, fbuf, -1, &rf, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, op);
    DeleteObject(pen);
}

static void init_print_render_ctx(CsRenderCtx *dst, const CsRenderCtx *base)
{
    *dst = *base;
    dst->dark_mode       = 0;
    dst->bevel_style     = 0;
    dst->th.is_dark      = 0;
    dst->th.bg           = RGB(255, 255, 255);
    dst->th.panel_bg     = RGB(246, 248, 250);
    dst->th.card_bg      = RGB(255, 255, 255);
    dst->th.card_hover   = RGB(244, 247, 252);
    dst->th.card_border  = RGB(210, 216, 224);
    dst->th.card_pin_bar = RGB(37, 99, 235);
    dst->th.text         = RGB(24, 28, 34);
    dst->th.text_dim     = RGB(105, 114, 126);
    dst->th.link         = RGB(24, 92, 194);
    dst->th.link_missing = RGB(180, 68, 68);
    dst->th.code_bg      = RGB(243, 245, 248);
    dst->th.code_text    = RGB(32, 38, 46);
    dst->th.quote_bar    = RGB(165, 178, 196);
    dst->th.border       = RGB(210, 216, 224);
    dst->th.grid_line    = 0;
    dst->th.grid_step    = 0;
}

static void write_outline_obj(PdfBuf *pdf, size_t *offsets, const PdfOutlineNode *n,
                              const int *page_obj_ids, int page_cnt)
{
    char buf[256];
    PdfOutlineNode *c;
    int p_idx = n->dest_page;
    if (p_idx < 0) p_idx = 0;
    if (p_idx >= page_cnt) p_idx = page_cnt - 1;

    offsets[n->obj_id] = pdf->len;
    _snprintf(buf, sizeof(buf), "%d 0 obj\n<< /Title ", n->obj_id);
    pbuf_puts(pdf, buf);
    pbuf_put_utf16be_hex(pdf, n->title);
    _snprintf(buf, sizeof(buf), " /Parent %d 0 R", n->parent->obj_id);
    pbuf_puts(pdf, buf);
    if (n->prev_sibling) {
        _snprintf(buf, sizeof(buf), " /Prev %d 0 R", n->prev_sibling->obj_id);
        pbuf_puts(pdf, buf);
    }
    if (n->next_sibling) {
        _snprintf(buf, sizeof(buf), " /Next %d 0 R", n->next_sibling->obj_id);
        pbuf_puts(pdf, buf);
    }
    if (n->first_child) {
        _snprintf(buf, sizeof(buf), " /First %d 0 R /Last %d 0 R /Count %d",
                  n->first_child->obj_id, n->last_child->obj_id, n->descendant_cnt);
        pbuf_puts(pdf, buf);
    }
    _snprintf(buf, sizeof(buf), " /Dest [%d 0 R /Fit] >>\nendobj\n", page_obj_ids[p_idx]);
    pbuf_puts(pdf, buf);

    for (c = n->first_child; c; c = c->next_sibling) {
        write_outline_obj(pdf, offsets, c, page_obj_ids, page_cnt);
    }
}

int hopnote_export_project_pdf(
    HWND owner,
    const CsStore *st,
    const CsRenderCtx *base_rc,
    const wchar_t *project_name,
    int sort_mode,
    const wchar_t *out_pdf_path,
    int ui_lang)
{
    int n, i;
    int *order = NULL;
    int *note_start_page = NULL; /* 0-based page index in body_pages */
    PdfPageImg *body_pages = NULL;
    int body_cnt = 0, body_cap = 0;
    PdfPageImg *toc_pages = NULL;
    int toc_cnt = 0, toc_cap = 0;
    CsRenderCtx prc;
    HDC hdc_scr = NULL, hdc_mem = NULL;
    HBITMAP hbm = NULL, old_bm = NULL;
    unsigned char *dib_bits = NULL;
    BITMAPINFO bmi;
    int stride;
    IWICImagingFactory *wic_fac = NULL;
    HRESULT hr_com;
    CsHitList dummy_hits;
    PdfOutlineNode *ol_root = NULL;
    int total_pages = 0;
    int ok = 0;

    (void)owner;
    if (!st || !base_rc || !out_pdf_path || !out_pdf_path[0] || st->count <= 0)
        return 0;

    n = st->count;
    order = (int *)malloc((size_t)n * sizeof(int));
    note_start_page = (int *)calloc((size_t)n, sizeof(int));
    if (!order || !note_start_page) {
        free(order);
        free(note_start_page);
        return 0;
    }
    n = cs_store_query(st, L"", sort_mode, order, n);
    if (n <= 0) {
        free(order);
        free(note_start_page);
        return 0;
    }

    init_print_render_ctx(&prc, base_rc);
    memset(&dummy_hits, 0, sizeof(dummy_hits));

    hr_com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                                &IID_IWICImagingFactory, (void **)&wic_fac)) || !wic_fac) {
        if (SUCCEEDED(hr_com)) CoUninitialize();
        free(order);
        free(note_start_page);
        return 0;
    }

    /* Create top-down 24-bit BGR DIB for A4 rendering */
    stride = ((PDF_A4_W_PX * 3 + 3) & ~3);
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = PDF_A4_W_PX;
    bmi.bmiHeader.biHeight = -PDF_A4_H_PX; /* top-down */
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 24;
    bmi.bmiHeader.biCompression = BI_RGB;

    hdc_scr = GetDC(NULL);
    hdc_mem = CreateCompatibleDC(hdc_scr);
    hbm = CreateDIBSection(hdc_mem, &bmi, DIB_RGB_COLORS, (void **)&dib_bits, NULL, 0);
    if (!hbm || !dib_bits) goto cleanup;
    old_bm = (HBITMAP)SelectObject(hdc_mem, hbm);

    /* 1. Render all notes into A4 pages */
    {
        RECT body_rc = { PDF_MARGIN_X, PDF_HEADER_H + 8, PDF_A4_W_PX - PDF_MARGIN_X, PDF_A4_H_PX - PDF_FOOTER_H - 8 };
        int page_body_h = body_rc.bottom - body_rc.top;
        HBRUSH wbr = CreateSolidBrush(RGB(255, 255, 255));
        RECT full_rc = { 0, 0, PDF_A4_W_PX, PDF_A4_H_PX };

        for (i = 0; i < n; i++) {
            int pidx = order[i];
            const CsPage *pg = &st->pages[pidx];
            const wchar_t *body = pg->body ? pg->body : L"";
            int scroll_y = 0;
            int content_h = 0;
            int sub_page = 0;

            note_start_page[i] = body_cnt;

            for (;;) {
                int saved;
                unsigned char *jpg = NULL;
                size_t jlen = 0;

                FillRect(hdc_mem, &full_rc, wbr);
                saved = SaveDC(hdc_mem);
                IntersectClipRect(hdc_mem, body_rc.left, body_rc.top, body_rc.right, body_rc.bottom);
                cs_hit_clear(&dummy_hits);
                content_h = cs_render_preview(hdc_mem, &prc, st, body, &body_rc, scroll_y, &dummy_hits);
                RestoreDC(hdc_mem, saved);

                draw_page_chrome(hdc_mem, &prc, project_name, pg->title, body_cnt + 1, 0);
                GdiFlush();

                if (encode_bgr_to_jpeg(wic_fac, dib_bits, PDF_A4_W_PX, PDF_A4_H_PX, stride, &jpg, &jlen)) {
                    if (body_cnt >= body_cap) {
                        int nc = body_cap ? body_cap * 2 : 32;
                        PdfPageImg *na = (PdfPageImg *)realloc(body_pages, (size_t)nc * sizeof(PdfPageImg));
                        if (!na) { free(jpg); break; }
                        body_pages = na;
                        body_cap = nc;
                    }
                    body_pages[body_cnt].jpeg = jpg;
                    body_pages[body_cnt].jpeg_len = jlen;
                    body_pages[body_cnt].w = PDF_A4_W_PX;
                    body_pages[body_cnt].h = PDF_A4_H_PX;
                    body_cnt++;
                }

                sub_page++;
                scroll_y += page_body_h - 18;
                if (scroll_y >= content_h || sub_page >= 40)
                    break;
            }
        }
        DeleteObject(wbr);
    }

    if (body_cnt <= 0) goto cleanup;

    /* 2. Build printable Table of Contents (TOC) pages showing tree order + page numbers */
    {
        const int line_h = 26;
        const int first_y = PDF_HEADER_H + 84;
        const int next_y  = PDF_HEADER_H + 22;
        const int max_y   = PDF_A4_H_PX - PDF_FOOTER_H - 18;
        int cur_y = first_y;
        int est_toc = 1;
        HBRUSH wbr = CreateSolidBrush(RGB(255, 255, 255));
        RECT full_rc = { 0, 0, PDF_A4_W_PX, PDF_A4_H_PX };

        /* Estimate TOC page count first so printed page numbers are exact */
        for (i = 0; i < n; i++) {
            if (cur_y + line_h > max_y) {
                est_toc++;
                cur_y = next_y;
            }
            cur_y += line_h;
        }

        cur_y = first_y;
        for (int tp = 0; tp < est_toc; tp++) {
            unsigned char *jpg = NULL;
            size_t jlen = 0;
            FillRect(hdc_mem, &full_rc, wbr);
            SetBkMode(hdc_mem, TRANSPARENT);

            if (tp == 0) {
                RECT rt = { PDF_MARGIN_X, PDF_HEADER_H + 14, PDF_A4_W_PX - PDF_MARGIN_X, PDF_HEADER_H + 54 };
                RECT rs = { PDF_MARGIN_X, PDF_HEADER_H + 52, PDF_A4_W_PX - PDF_MARGIN_X, PDF_HEADER_H + 76 };
                SYSTEMTIME lt;
                wchar_t sub[256];
                GetLocalTime(&lt);
                SelectObject(hdc_mem, prc.f_title);
                SetTextColor(hdc_mem, RGB(20, 26, 36));
                DrawTextW(hdc_mem, project_name ? project_name : L"HopNote", -1, &rt,
                          DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                SelectObject(hdc_mem, prc.f_small);
                SetTextColor(hdc_mem, RGB(105, 114, 126));
                _snwprintf(sub, 255, ui_lang ? L"Table of Contents  |  %d Notes  |  %04d-%02d-%02d"
                                             : L"\u76EE\u6B21  |  %d \u30DA\u30FC\u30B8  |  %04d-%02d-%02d",
                           n, lt.wYear, lt.wMonth, lt.wDay);
                sub[255] = L'\0';
                DrawTextW(hdc_mem, sub, -1, &rs, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }

            {
                int y = (tp == 0) ? first_y : next_y;
                int idx_cursor = 0;
                int scan_y = first_y;
                int scan_p = 0;
                HPEN dot_pen = CreatePen(PS_DOT, 1, RGB(215, 220, 228));
                HGDIOBJ op = SelectObject(hdc_mem, dot_pen);

                for (idx_cursor = 0; idx_cursor < n; idx_cursor++) {
                    if (scan_y + line_h > max_y) {
                        scan_p++;
                        scan_y = next_y;
                    }
                    if (scan_p == tp) {
                        const CsPage *pg = &st->pages[order[idx_cursor]];
                        int depth = 0;
                        const wchar_t *p = pg->title;
                        while (*p) { if (*p == L'/') depth++; p++; }
                        if (depth > 4) depth = 4;
                        {
                            int ind = depth * 18;
                            RECT r_nm = { PDF_MARGIN_X + ind, y, PDF_A4_W_PX - PDF_MARGIN_X - 70, y + line_h };
                            RECT r_pg = { PDF_A4_W_PX - PDF_MARGIN_X - 64, y, PDF_A4_W_PX - PDF_MARGIN_X, y + line_h };
                            wchar_t pnum[32];
                            wchar_t tline[CS_MAX_TITLE + 8];
                            _snwprintf(tline, CS_MAX_TITLE + 7, L"%ls%ls",
                                       pg->pinned ? L"\u2605 " : L"", pg->title);
                            tline[CS_MAX_TITLE + 7] = L'\0';
                            SelectObject(hdc_mem, depth == 0 ? prc.f_body : prc.f_small);
                            SetTextColor(hdc_mem, RGB(30, 36, 46));
                            DrawTextW(hdc_mem, tline, -1, &r_nm, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                            _snwprintf(pnum, 31, L"%d", est_toc + note_start_page[idx_cursor] + 1);
                            pnum[31] = L'\0';
                            SelectObject(hdc_mem, prc.f_small);
                            SetTextColor(hdc_mem, RGB(95, 106, 120));
                            DrawTextW(hdc_mem, pnum, -1, &r_pg, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                            MoveToEx(hdc_mem, PDF_MARGIN_X + ind, y + line_h - 1, NULL);
                            LineTo(hdc_mem, PDF_A4_W_PX - PDF_MARGIN_X, y + line_h - 1);
                        }
                        y += line_h;
                    }
                    scan_y += line_h;
                }
                SelectObject(hdc_mem, op);
                DeleteObject(dot_pen);
            }

            draw_page_chrome(hdc_mem, &prc, project_name,
                             ui_lang ? L"Table of Contents" : L"\u76EE\u6B21",
                             tp + 1, est_toc + body_cnt);
            GdiFlush();

            if (encode_bgr_to_jpeg(wic_fac, dib_bits, PDF_A4_W_PX, PDF_A4_H_PX, stride, &jpg, &jlen)) {
                if (toc_cnt >= toc_cap) {
                    int nc = toc_cap ? toc_cap * 2 : 8;
                    PdfPageImg *na = (PdfPageImg *)realloc(toc_pages, (size_t)nc * sizeof(PdfPageImg));
                    if (!na) { free(jpg); break; }
                    toc_pages = na;
                    toc_cap = nc;
                }
                toc_pages[toc_cnt].jpeg = jpg;
                toc_pages[toc_cnt].jpeg_len = jlen;
                toc_pages[toc_cnt].w = PDF_A4_W_PX;
                toc_pages[toc_cnt].h = PDF_A4_H_PX;
                toc_cnt++;
            }
        }
        DeleteObject(wbr);
    }

    total_pages = toc_cnt + body_cnt;

    /* 3. Build PDF Outlines (left-pane bookmark tree mirroring HopNote's tree) */
    ol_root = ol_new(L"ROOT", 0);
    if (ol_root) {
        PdfOutlineNode *n_all, *n_pin = NULL, *n_mon = NULL;
        int pin_cnt = 0;

        ol_add_child(ol_root, ui_lang ? L"Table of Contents" : L"\u76EE\u6B21", 0);

        /* Pinned group */
        for (i = 0; i < n; i++)
            if (st->pages[order[i]].pinned) pin_cnt++;
        if (pin_cnt > 0) {
            wchar_t lbl[96];
            _snwprintf(lbl, 95, L"%ls (%d)", ui_lang ? L"Pinned" : L"\u30D4\u30F3\u7559\u3081", pin_cnt);
            lbl[95] = L'\0';
            n_pin = ol_add_child(ol_root, lbl, toc_cnt + note_start_page[0]);
            for (i = 0; i < n; i++) {
                if (st->pages[order[i]].pinned) {
                    ol_add_child(n_pin, st->pages[order[i]].title, toc_cnt + note_start_page[i]);
                }
            }
        }

        /* All pages with '/' hierarchy (same as HopNote left tree) */
        {
            wchar_t lbl[96];
            _snwprintf(lbl, 95, L"%ls (%d)", ui_lang ? L"All" : L"\u3059\u3079\u3066", n);
            lbl[95] = L'\0';
            n_all = ol_add_child(ol_root, lbl, toc_cnt);
            for (i = 0; i < n; i++) {
                const wchar_t *cur = st->pages[order[i]].title;
                const wchar_t *slash;
                PdfOutlineNode *parent = n_all;
                int dest = toc_cnt + note_start_page[i];
                while ((slash = wcschr(cur, L'/')) != NULL) {
                    wchar_t seg[CS_MAX_TITLE];
                    size_t slen = (size_t)(slash - cur);
                    PdfOutlineNode *dir_node;
                    if (slen >= CS_MAX_TITLE) slen = CS_MAX_TITLE - 1;
                    memcpy(seg, cur, slen * sizeof(wchar_t));
                    seg[slen] = L'\0';
                    dir_node = ol_find_child(parent, seg);
                    if (!dir_node)
                        dir_node = ol_add_child(parent, seg, dest);
                    parent = dir_node;
                    cur = slash + 1;
                }
                ol_add_child(parent, cur[0] ? cur : st->pages[order[i]].title, dest);
            }
        }

        /* By Month (YYYY-MM) */
        n_mon = ol_add_child(ol_root, ui_lang ? L"By Month" : L"\u6708\u5225", toc_cnt);
        for (i = 0; i < n; i++) {
            const CsPage *pg = &st->pages[order[i]];
            time_t ut = (time_t)pg->updated;
            struct tm *ltm = (ut > 0) ? localtime(&ut) : NULL;
            wchar_t mkey[32];
            PdfOutlineNode *mnode;
            int dest = toc_cnt + note_start_page[i];
            if (ltm)
                _snwprintf(mkey, 31, L"%04d-%02d", ltm->tm_year + 1900, ltm->tm_mon + 1);
            else
                wcscpy(mkey, L"Unknown");
            mkey[31] = L'\0';
            mnode = ol_find_child(n_mon, mkey);
            if (!mnode) mnode = ol_add_child(n_mon, mkey, dest);
            ol_add_child(mnode, pg->title, dest);
        }
    }

    /* 4. Serialize PDF 1.4 file */
    {
        PdfBuf pdf = {0};
        int *page_obj_ids = (int *)calloc((size_t)total_pages, sizeof(int));
        int *img_obj_ids  = (int *)calloc((size_t)total_pages, sizeof(int));
        int *cnt_obj_ids  = (int *)calloc((size_t)total_pages, sizeof(int));
        int next_id = 3; /* 1=Catalog, 2=Pages */
        int total_objs;
        size_t *offsets = NULL;
        size_t xref_pos;
        char line[512];

        for (i = 0; i < total_pages; i++) {
            page_obj_ids[i] = next_id++;
            img_obj_ids[i]  = next_id++;
            cnt_obj_ids[i]  = next_id++;
        }
        if (ol_root)
            ol_assign_ids(ol_root, &next_id);
        total_objs = next_id;
        offsets = (size_t *)calloc((size_t)total_objs, sizeof(size_t));

        pbuf_puts(&pdf, "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n");

        /* 1: Catalog (open Outlines left pane automatically) */
        offsets[1] = pdf.len;
        if (ol_root && ol_root->first_child) {
            _snprintf(line, sizeof(line),
                      "1 0 obj\n<< /Type /Catalog /Pages 2 0 R /Outlines %d 0 R /PageMode /UseOutlines >>\nendobj\n",
                      ol_root->obj_id);
        } else {
            _snprintf(line, sizeof(line),
                      "1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n");
        }
        pbuf_puts(&pdf, line);

        /* 2: Pages */
        offsets[2] = pdf.len;
        _snprintf(line, sizeof(line), "2 0 obj\n<< /Type /Pages /Count %d /Kids [", total_pages);
        pbuf_puts(&pdf, line);
        for (i = 0; i < total_pages; i++) {
            _snprintf(line, sizeof(line), "%d 0 R ", page_obj_ids[i]);
            pbuf_puts(&pdf, line);
        }
        pbuf_puts(&pdf, "] >>\nendobj\n");

        /* Page, Image XObject, and Content Stream objects */
        for (i = 0; i < total_pages; i++) {
            const PdfPageImg *pi = (i < toc_cnt) ? &toc_pages[i] : &body_pages[i - toc_cnt];
            char cstream[128];
            _snprintf(cstream, sizeof(cstream), "q %.2f 0 0 %.2f 0 0 cm /Im0 Do Q\n",
                      PDF_A4_W_PT, PDF_A4_H_PT);

            offsets[page_obj_ids[i]] = pdf.len;
            _snprintf(line, sizeof(line),
                      "%d 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 %.2f %.2f] "
                      "/Resources << /XObject << /Im0 %d 0 R >> >> /Contents %d 0 R >>\nendobj\n",
                      page_obj_ids[i], PDF_A4_W_PT, PDF_A4_H_PT, img_obj_ids[i], cnt_obj_ids[i]);
            pbuf_puts(&pdf, line);

            offsets[img_obj_ids[i]] = pdf.len;
            _snprintf(line, sizeof(line),
                      "%d 0 obj\n<< /Type /XObject /Subtype /Image /Width %d /Height %d "
                      "/ColorSpace /DeviceRGB /BitsPerComponent 8 /Filter /DCTDecode /Length %lu >>\nstream\n",
                      img_obj_ids[i], pi->w, pi->h, (unsigned long)pi->jpeg_len);
            pbuf_puts(&pdf, line);
            pbuf_append(&pdf, pi->jpeg, pi->jpeg_len);
            pbuf_puts(&pdf, "\nendstream\nendobj\n");

            offsets[cnt_obj_ids[i]] = pdf.len;
            _snprintf(line, sizeof(line),
                      "%d 0 obj\n<< /Length %lu >>\nstream\n%sendstream\nendobj\n",
                      cnt_obj_ids[i], (unsigned long)strlen(cstream), cstream);
            pbuf_puts(&pdf, line);
        }

        /* Outlines tree */
        if (ol_root && ol_root->first_child) {
            PdfOutlineNode *c;
            offsets[ol_root->obj_id] = pdf.len;
            _snprintf(line, sizeof(line),
                      "%d 0 obj\n<< /Type /Outlines /First %d 0 R /Last %d 0 R /Count %d >>\nendobj\n",
                      ol_root->obj_id, ol_root->first_child->obj_id, ol_root->last_child->obj_id,
                      ol_root->descendant_cnt);
            pbuf_puts(&pdf, line);
            for (c = ol_root->first_child; c; c = c->next_sibling) {
                write_outline_obj(&pdf, offsets, c, page_obj_ids, total_pages);
            }
        }

        /* Cross-reference table */
        xref_pos = pdf.len;
        _snprintf(line, sizeof(line), "xref\n0 %d\n0000000000 65535 f \n", total_objs);
        pbuf_puts(&pdf, line);
        for (i = 1; i < total_objs; i++) {
            _snprintf(line, sizeof(line), "%010lu 00000 n \n", (unsigned long)offsets[i]);
            pbuf_puts(&pdf, line);
        }
        _snprintf(line, sizeof(line),
                  "trailer\n<< /Size %d /Root 1 0 R >>\nstartxref\n%lu\n%%%%EOF\n",
                  total_objs, (unsigned long)xref_pos);
        pbuf_puts(&pdf, line);

        /* Write to disk */
        {
            HANDLE hf = CreateFileW(out_pdf_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                    FILE_ATTRIBUTE_NORMAL, NULL);
            if (hf != INVALID_HANDLE_VALUE) {
                DWORD written = 0;
                if (WriteFile(hf, pdf.data, (DWORD)pdf.len, &written, NULL) && written == (DWORD)pdf.len)
                    ok = total_pages;
                CloseHandle(hf);
            }
        }

        free(offsets);
        free(page_obj_ids);
        free(img_obj_ids);
        free(cnt_obj_ids);
        free(pdf.data);
    }

cleanup:
    cs_hit_free(&dummy_hits);
    ol_free(ol_root);
    for (i = 0; i < body_cnt; i++) free(body_pages[i].jpeg);
    free(body_pages);
    for (i = 0; i < toc_cnt; i++) free(toc_pages[i].jpeg);
    free(toc_pages);
    if (old_bm && hdc_mem) SelectObject(hdc_mem, old_bm);
    if (hbm) DeleteObject(hbm);
    if (hdc_mem) DeleteDC(hdc_mem);
    if (hdc_scr) ReleaseDC(NULL, hdc_scr);
    if (wic_fac) IWICImagingFactory_Release(wic_fac);
    if (SUCCEEDED(hr_com)) CoUninitialize();
    free(order);
    free(note_start_page);
    return ok;
}
