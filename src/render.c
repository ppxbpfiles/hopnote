#define COBJMACROS
#include "render.h"
#include "susie_img.h"
#include <wincodec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* -------------------------------------------------------------------------
 * Small HBITMAP image cache for inline images & card thumbnails (via WIC)
 * ------------------------------------------------------------------------- */
#define IMG_CACHE_MAX 48

typedef struct ImgSlot {
    wchar_t path[MAX_PATH * 2];
    HBITMAP hbm;
    int     w;
    int     h;
    int     failed;
} ImgSlot;

static ImgSlot g_img_cache[IMG_CACHE_MAX];
static int     g_img_cache_cnt = 0;

void cs_render_clear_img_cache(void)
{
    int i;
    for (i = 0; i < g_img_cache_cnt; i++) {
        if (g_img_cache[i].hbm) DeleteObject(g_img_cache[i].hbm);
    }
    memset(g_img_cache, 0, sizeof(g_img_cache));
    g_img_cache_cnt = 0;
}

static const ImgSlot *load_cached_image(const wchar_t *full_path)
{
    int i;
    IWICImagingFactory *fac = NULL;
    IWICBitmapDecoder *dec = NULL;
    IWICBitmapFrameDecode *frm = NULL;
    IWICFormatConverter *conv = NULL;
    IWICBitmapScaler *scaler = NULL;
    IWICBitmapSource *src = NULL;
    UINT w = 0, h = 0, tw = 0, th = 0;
    HBITMAP hbm = NULL;
    ImgSlot *slot;

    for (i = 0; i < g_img_cache_cnt; i++) {
        if (_wcsicmp(g_img_cache[i].path, full_path) == 0)
            return g_img_cache[i].failed ? NULL : &g_img_cache[i];
    }

    if (g_img_cache_cnt >= IMG_CACHE_MAX) {
        if (g_img_cache[0].hbm) DeleteObject(g_img_cache[0].hbm);
        memmove(&g_img_cache[0], &g_img_cache[1], (IMG_CACHE_MAX - 1) * sizeof(ImgSlot));
        g_img_cache_cnt = IMG_CACHE_MAX - 1;
    }

    slot = &g_img_cache[g_img_cache_cnt++];
    memset(slot, 0, sizeof(*slot));
    wcsncpy(slot->path, full_path, MAX_PATH * 2 - 1);
    slot->failed = 1;

    if (SUCCEEDED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                                   &IID_IWICImagingFactory, (void **)&fac)) && fac) {
        if (SUCCEEDED(IWICImagingFactory_CreateDecoderFromFilename(
                fac, full_path, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) && dec) {
            if (SUCCEEDED(IWICBitmapDecoder_GetFrame(dec, 0, &frm)) && frm) {
                IWICBitmapFrameDecode_GetSize(frm, &w, &h);
                if (w > 0 && h > 0) {
                    tw = w; th = h;
                    if (tw > 800) { th = (UINT)((uint64_t)h * 800 / w); tw = 800; }
                    if (th > 600) { tw = (UINT)((uint64_t)tw * 600 / th); th = 600; }
                    if (tw < 1) tw = 1;
                    if (th < 1) th = 1;
                    if (tw != w || th != h) {
                        if (SUCCEEDED(IWICImagingFactory_CreateBitmapScaler(fac, &scaler)) && scaler &&
                            SUCCEEDED(IWICBitmapScaler_Initialize(scaler, (IWICBitmapSource *)frm, tw, th, WICBitmapInterpolationModeFant))) {
                            src = (IWICBitmapSource *)scaler;
                        } else {
                            tw = w; th = h;
                            src = (IWICBitmapSource *)frm;
                        }
                    } else {
                        src = (IWICBitmapSource *)frm;
                    }
                    if (SUCCEEDED(IWICImagingFactory_CreateFormatConverter(fac, &conv)) && conv &&
                        SUCCEEDED(IWICFormatConverter_Initialize(conv, src, &GUID_WICPixelFormat32bppBGRA,
                                                                 WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom))) {
                        BITMAPINFO bmi;
                        void *bits = NULL;
                        HDC hdc = GetDC(NULL);
                        memset(&bmi, 0, sizeof(bmi));
                        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                        bmi.bmiHeader.biWidth = (LONG)tw;
                        bmi.bmiHeader.biHeight = -(LONG)th;
                        bmi.bmiHeader.biPlanes = 1;
                        bmi.bmiHeader.biBitCount = 32;
                        bmi.bmiHeader.biCompression = BI_RGB;
                        hbm = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
                        ReleaseDC(NULL, hdc);
                        if (hbm && bits) {
                            if (SUCCEEDED(IWICFormatConverter_CopyPixels(conv, NULL, tw * 4, tw * th * 4, (BYTE *)bits))) {
                                slot->hbm = hbm;
                                slot->w = (int)tw;
                                slot->h = (int)th;
                                slot->failed = 0;
                                hbm = NULL;
                            }
                        }
                        if (hbm) DeleteObject(hbm);
                    }
                }
            }
        }
    }
    if (conv) IWICFormatConverter_Release(conv);
    if (scaler) IWICBitmapScaler_Release(scaler);
    if (frm) IWICBitmapFrameDecode_Release(frm);
    if (dec) IWICBitmapDecoder_Release(dec);
    if (fac) IWICImagingFactory_Release(fac);
    if (slot->failed) {
        int sw = 0, sh = 0;
        HBITMAP shbm = susie_load_image_hbitmap(full_path, 800, 600, &sw, &sh);
        if (shbm) {
            slot->hbm = shbm;
            slot->w = sw;
            slot->h = sh;
            slot->failed = 0;
        }
    }
    return slot->failed ? NULL : slot;
}

/* -------------------------------------------------------------------------
 * Theme & Fonts
 * ------------------------------------------------------------------------- */
static void apply_theme(CsTheme *th, int dark)
{
    if (dark) {
        th->bg            = RGB(24, 26, 32);
        th->panel_bg      = RGB(30, 33, 41);
        th->card_bg       = RGB(38, 42, 52);
        th->card_hover    = RGB(48, 54, 68);
        th->card_border   = RGB(64, 70, 86);
        th->card_pin_bar  = RGB(68, 170, 118);
        th->text          = RGB(230, 234, 242);
        th->text_dim      = RGB(150, 158, 174);
        th->link          = RGB(102, 178, 255);
        th->link_missing  = RGB(224, 132, 112);
        th->code_bg       = RGB(18, 20, 26);
        th->code_text     = RGB(205, 224, 205);
        th->quote_bar     = RGB(95, 112, 145);
        th->hub_badge_bg  = RGB(52, 86, 132);
        th->hub_badge_fg  = RGB(225, 238, 255);
        th->hop1_badge_bg = RGB(44, 110, 80);
        th->hop1_badge_fg = RGB(225, 250, 236);
        th->border        = RGB(58, 64, 78);
    } else {
        th->bg            = RGB(242, 244, 247);
        th->panel_bg      = RGB(248, 249, 251);
        th->card_bg       = RGB(255, 255, 255);
        th->card_hover    = RGB(244, 248, 255);
        th->card_border   = RGB(214, 220, 228);
        th->card_pin_bar  = RGB(56, 168, 108);
        th->text          = RGB(36, 40, 48);
        th->text_dim      = RGB(112, 120, 134);
        th->link          = RGB(32, 108, 208);
        th->link_missing  = RGB(200, 86, 72);
        th->code_bg       = RGB(240, 242, 246);
        th->code_text     = RGB(42, 52, 68);
        th->quote_bar     = RGB(175, 186, 202);
        th->hub_badge_bg  = RGB(218, 232, 252);
        th->hub_badge_fg  = RGB(32, 82, 152);
        th->hop1_badge_bg = RGB(212, 242, 224);
        th->hop1_badge_fg = RGB(28, 104, 62);
        th->border        = RGB(212, 218, 226);
    }
}

static HFONT make_font(const wchar_t *face, int h, int weight, int italic, int under, int strike)
{
    return CreateFontW(-h, 0, 0, 0, weight, italic ? TRUE : FALSE,
                       under ? TRUE : FALSE, strike ? TRUE : FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

void cs_render_init(CsRenderCtx *rc, int dark_mode)
{
    const wchar_t *ui = L"Meiryo UI";
    const wchar_t *mono = L"Consolas";
    memset(rc, 0, sizeof(*rc));
    rc->dark_mode = dark_mode ? 1 : 0;
    apply_theme(&rc->th, rc->dark_mode);
    rc->f_title  = make_font(ui, 22, FW_BOLD,   0, 0, 0);
    rc->f_h1     = make_font(ui, 19, FW_BOLD,   0, 0, 0);
    rc->f_h2     = make_font(ui, 16, FW_BOLD,   0, 0, 0);
    rc->f_body   = make_font(ui, 14, FW_NORMAL, 0, 0, 0);
    rc->f_bold   = make_font(ui, 14, FW_BOLD,   0, 0, 0);
    rc->f_italic = make_font(ui, 14, FW_NORMAL, 1, 0, 0);
    rc->f_strike = make_font(ui, 14, FW_NORMAL, 0, 0, 1);
    rc->f_under  = make_font(ui, 14, FW_NORMAL, 0, 1, 0);
    rc->f_small  = make_font(ui, 12, FW_NORMAL, 0, 0, 0);
    rc->f_code   = make_font(mono, 13, FW_NORMAL, 0, 0, 0);
}

void cs_render_set_dark(CsRenderCtx *rc, int dark_mode)
{
    rc->dark_mode = dark_mode ? 1 : 0;
    apply_theme(&rc->th, rc->dark_mode);
}

void cs_render_free(CsRenderCtx *rc)
{
    if (rc->f_title)  DeleteObject(rc->f_title);
    if (rc->f_h1)     DeleteObject(rc->f_h1);
    if (rc->f_h2)     DeleteObject(rc->f_h2);
    if (rc->f_body)   DeleteObject(rc->f_body);
    if (rc->f_bold)   DeleteObject(rc->f_bold);
    if (rc->f_italic) DeleteObject(rc->f_italic);
    if (rc->f_strike) DeleteObject(rc->f_strike);
    if (rc->f_under)  DeleteObject(rc->f_under);
    if (rc->f_small)  DeleteObject(rc->f_small);
    if (rc->f_code)   DeleteObject(rc->f_code);
    memset(rc, 0, sizeof(*rc));
    cs_render_clear_img_cache();
}

/* -------------------------------------------------------------------------
 * Hit list helpers
 * ------------------------------------------------------------------------- */
void cs_hit_clear(CsHitList *hl)
{
    hl->count = 0;
}

void cs_hit_free(CsHitList *hl)
{
    free(hl->items);
    memset(hl, 0, sizeof(*hl));
}

static void hit_add(CsHitList *hl, const RECT *rc, int kind, int page_idx, const wchar_t *target)
{
    CsHitItem *it;
    if (!hl) return;
    if (hl->count >= hl->cap) {
        int ncap = hl->cap ? hl->cap * 2 : 64;
        CsHitItem *ni = (CsHitItem *)realloc(hl->items, (size_t)ncap * sizeof(CsHitItem));
        if (!ni) return;
        hl->items = ni;
        hl->cap = ncap;
    }
    it = &hl->items[hl->count++];
    it->rc = *rc;
    it->kind = kind;
    it->page_idx = page_idx;
    if (target) {
        wcsncpy(it->target, target, CS_MAX_TITLE - 1);
        it->target[CS_MAX_TITLE - 1] = L'\0';
    } else {
        it->target[0] = L'\0';
    }
}

int cs_hit_test(const CsHitList *hl, int x, int y)
{
    int i;
    POINT pt = { x, y };
    for (i = 0; i < hl->count; i++) {
        if (PtInRect(&hl->items[i].rc, pt))
            return i;
    }
    return -1;
}

static void draw_card_box(HDC hdc, const CsTheme *th, const RECT *r, int hovered, int pinned)
{
    HBRUSH br = CreateSolidBrush(hovered ? th->card_hover : th->card_bg);
    HPEN pen = CreatePen(PS_SOLID, 1, hovered ? th->link : th->card_border);
    HGDIOBJ ob = SelectObject(hdc, br);
    HGDIOBJ op = SelectObject(hdc, pen);
    RoundRect(hdc, r->left, r->top, r->right, r->bottom, 6, 6);
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(br);
    DeleteObject(pen);

    if (pinned) {
        RECT bar = { r->left + 2, r->top + 1, r->right - 2, r->top + 5 };
        HBRUSH pbr = CreateSolidBrush(th->card_pin_bar);
        FillRect(hdc, &bar, pbr);
        DeleteObject(pbr);
    }
}

static int resolve_local_image_path(const CsStore *st, const wchar_t *token, wchar_t *out, size_t cap)
{
    const wchar_t *ext;
    size_t i;
    if (!token || !token[0]) return 0;
    if (_wcsnicmp(token, L"http://", 7) == 0 || _wcsnicmp(token, L"https://", 8) == 0)
        return 0;
    ext = wcsrchr(token, L'.');
    if (!ext || (_wcsicmp(ext, L".png") != 0 && _wcsicmp(ext, L".jpg") != 0 &&
                 _wcsicmp(ext, L".jpeg") != 0 && _wcsicmp(ext, L".webp") != 0 &&
                 _wcsicmp(ext, L".bmp") != 0 && _wcsicmp(ext, L".gif") != 0 &&
                 _wcsicmp(ext, L".tif") != 0 && _wcsicmp(ext, L".tiff") != 0 &&
                 !susie_is_ext_supported(ext)))
        return 0;

    if ((token[0] && token[1] == L':') || token[0] == L'\\') {
        wcsncpy(out, token, cap - 1);
        out[cap - 1] = L'\0';
    } else {
        const wchar_t *rel = token;
        if (wcsncmp(rel, L"./", 2) == 0 || wcsncmp(rel, L".\\", 2) == 0) rel += 2;
        _snwprintf(out, cap - 1, L"%ls\\%ls", st->notes_dir, rel);
        out[cap - 1] = L'\0';
    }
    for (i = 0; out[i]; i++) {
        if (out[i] == L'/') out[i] = L'\\';
    }
    return 1;
}

static void draw_card_rendered_body(HDC hdc, const CsRenderCtx *rc, const CsStore *st, const CsPage *p, const RECT *sr)
{
    const CsTheme *th = &rc->th;
    const wchar_t *s = p->body ? p->body : L"";
    int y = sr->top;
    int line_no = 0;
    int sav = SaveDC(hdc);
    (void)st;
    IntersectClipRect(hdc, sr->left, sr->top, sr->right, sr->bottom);

    while (*s && y < sr->bottom) {
        const wchar_t *eol = s;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
        if (line_no > 0) {
            const wchar_t *t = s;
            int ind = 0;
            while (t < eol && (*t == L' ' || *t == L'\t')) { ind++; t++; }
            if (t < eol) {
                wchar_t clean[180];
                size_t o = 0;
                const wchar_t *q = t;
                int is_head = 0, is_link_line = 0;

                if (*q == L'#' && q + 1 < eol && (q[1] == L' ' || q[1] == L'#')) {
                    while (q < eol && *q == L'#') q++;
                    while (q < eol && *q == L' ') q++;
                    is_head = 1;
                } else if ((*q == L'-' || *q == L'*') && q + 1 < eol && q[1] == L' ') {
                    q += 2;
                    ind = (ind > 0) ? ind : 1;
                } else if (*q == L'>') {
                    q++;
                    if (q < eol && *q == L' ') q++;
                }

                if (ind > 0 && o + 2 < 179) {
                    clean[o++] = 0x2022;
                    clean[o++] = L' ';
                }

                while (q < eol && o + 2 < 179) {
                    if (*q == L'[' && q + 1 < eol && q[1] == L'[') {
                        const wchar_t *ce = q + 2;
                        while (ce + 1 < eol && !(ce[0] == L']' && ce[1] == L']')) ce++;
                        if (ce + 1 < eol) {
                            const wchar_t *c = q + 2;
                            while (c < ce && *c != L'|' && o + 1 < 179) clean[o++] = *c++;
                            is_link_line = 1;
                            q = ce + 2;
                            continue;
                        }
                    } else if (*q == L'[') {
                        const wchar_t *ce = q + 1;
                        while (ce < eol && *ce != L']') ce++;
                        if (ce < eol) {
                            const wchar_t *c = q + 1;
                            if ((*c == L'*' || *c == L'/' || *c == L'-' || *c == L'_') && wcschr(c, L' ') != NULL && wcschr(c, L' ') < ce) {
                                if (*c == L'*') is_head = 1;
                                c = wcschr(c, L' ') + 1;
                            } else {
                                is_link_line = 1;
                            }
                            while (c < ce && o + 1 < 179) clean[o++] = *c++;
                            q = ce + 1;
                            continue;
                        }
                    } else if ((*q == L'*' && q + 1 < eol && q[1] == L'*') || (*q == L'~' && q + 1 < eol && q[1] == L'~')) {
                        q += 2;
                        continue;
                    } else if (*q == L'`') {
                        q++;
                        continue;
                    }
                    clean[o++] = *q++;
                }
                clean[o] = L'\0';
                if (o > 0) {
                    RECT lr = { sr->left, y, sr->right, y + 16 };
                    SelectObject(hdc, is_head ? rc->f_bold : rc->f_small);
                    SetTextColor(hdc, is_head ? th->text : (is_link_line ? th->link : th->text_dim));
                    DrawTextW(hdc, clean, (int)o, &lr, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
                    y += 16;
                }
            }
        }
        line_no++;
        if (*eol == L'\r' && eol[1] == L'\n') s = eol + 2;
        else if (*eol == L'\r' || *eol == L'\n') s = eol + 1;
        else break;
    }
    RestoreDC(hdc, sav);
}

/* -------------------------------------------------------------------------
 * 1. Top Card Grid View (Cosense Home)
 * ------------------------------------------------------------------------- */
int cs_render_card_grid(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const int *indices,
    int count,
    const RECT *area,
    int scroll_y,
    int hover_idx,
    CsHitList *hits)
{
    const CsTheme *th = &rc->th;
    int cw = area->right - area->left;
    int pad = 16;
    int gap = 12;
    int card_w = 186;
    int card_h = 158;
    int cols, i;
    HBRUSH bg_br = CreateSolidBrush(th->bg);

    cs_hit_clear(hits);
    FillRect(hdc, area, bg_br);
    DeleteObject(bg_br);

    if (cw < card_w + pad * 2) card_w = cw - pad * 2;
    if (card_w < 120) card_w = 120;
    cols = (cw - pad * 2 + gap) / (card_w + gap);
    if (cols < 1) cols = 1;
    /* Expand cards slightly to fill width cleanly */
    card_w = (cw - pad * 2 - gap * (cols - 1)) / cols;
    if (card_w > 240) card_w = 240;

    SetBkMode(hdc, TRANSPARENT);

    if (count == 0) {
        RECT er = *area;
        SelectObject(hdc, rc->f_body);
        SetTextColor(hdc, th->text_dim);
        DrawTextW(hdc, L"\u30DA\u30FC\u30B8\u304C\u3042\u308A\u307E\u305B\u3093\u3002\u4E0A\u90E8\u306E\u300C+ \u65B0\u898F\u300D\u307E\u305F\u306F Ctrl+N \u3067\u4F5C\u6210\u3067\u304D\u307E\u3059\u3002",
                  -1, &er, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return area->bottom - area->top;
    }

    for (i = 0; i < count; i++) {
        int col = i % cols;
        int row = i / cols;
        int x = area->left + pad + col * (card_w + gap);
        int y = area->top + pad + row * (card_h + gap) - scroll_y;
        RECT cr = { x, y, x + card_w, y + card_h };
        const CsPage *p = &st->pages[indices[i]];

        if (cr.bottom >= area->top && cr.top <= area->bottom) {
            RECT tr = { cr.left + 10, cr.top + 10, cr.right - 10, cr.top + 48 };
            RECT sr = { cr.left + 10, cr.top + 52, cr.right - 10, cr.bottom - 22 };
            RECT fr = { cr.left + 10, cr.bottom - 20, cr.right - 10, cr.bottom - 6 };
            wchar_t meta[64];

            draw_card_box(hdc, th, &cr, (indices[i] == hover_idx), p->pinned);

            SelectObject(hdc, rc->f_bold);
            SetTextColor(hdc, th->text);
            DrawTextW(hdc, p->title, -1, &tr, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);

            if (p->thumb_rel[0]) {
                wchar_t full[MAX_PATH * 2];
                const ImgSlot *img = resolve_local_image_path(st, p->thumb_rel, full, MAX_PATH * 2)
                                     ? load_cached_image(full) : NULL;
                if (img && img->hbm) {
                    int aw = sr.right - sr.left;
                    int ah = sr.bottom - sr.top;
                    double sx = (double)aw / (double)img->w;
                    double sy = (double)ah / (double)img->h;
                    double sc = (sx < sy) ? sx : sy;
                    int dw = (int)(img->w * sc);
                    int dh = (int)(img->h * sc);
                    HDC hImg = CreateCompatibleDC(hdc);
                    HGDIOBJ old = SelectObject(hImg, img->hbm);
                    SetStretchBltMode(hdc, HALFTONE);
                    StretchBlt(hdc, sr.left + (aw - dw) / 2, sr.top + (ah - dh) / 2, dw, dh,
                               hImg, 0, 0, img->w, img->h, SRCCOPY);
                    SelectObject(hImg, old);
                    DeleteDC(hImg);
                } else {
                    draw_card_rendered_body(hdc, rc, st, p, &sr);
                }
            } else {
                draw_card_rendered_body(hdc, rc, st, p, &sr);
            }

            SelectObject(hdc, rc->f_small);
            SetTextColor(hdc, th->text_dim);
            _snwprintf(meta, 63, L"%ls%d links", p->pinned ? L"\u2605 " : L"", p->link_cnt + p->backlink_cnt);
            meta[63] = L'\0';
            DrawTextW(hdc, meta, -1, &fr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            hit_add(hits, &cr, 0, indices[i], p->title);
        }
    }

    {
        int rows = (count + cols - 1) / cols;
        return pad * 2 + rows * (card_h + gap);
    }
}

/* -------------------------------------------------------------------------
 * 2. Cosense Rendered Preview Pane
 * ------------------------------------------------------------------------- */
static void draw_inline_runs(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const wchar_t *s,
    const wchar_t *eol,
    int x0,
    int max_x,
    int *py,
    const RECT *area,
    CsHitList *hits)
{
    const CsTheme *th = &rc->th;
    int x = x0;
    int line_h = 21;
    const wchar_t *p = s;

    while (p < eol) {
        /* Markdown inline code `code` */
        if (*p == L'`') {
            const wchar_t *ce = p + 1;
            while (ce < eol && *ce != L'`') ce++;
            if (ce < eol && ce > p + 1) {
                SIZE sz = { 0, 0 };
                RECT cr;
                SelectObject(hdc, rc->f_code);
                GetTextExtentPoint32W(hdc, p + 1, (int)(ce - (p + 1)), &sz);
                if (x > x0 && x + sz.cx + 6 > max_x) { *py += line_h; x = x0; }
                SetRect(&cr, x, *py + 1, x + sz.cx + 6, *py + line_h - 1);
                if (cr.bottom >= area->top && cr.top <= area->bottom) {
                    HBRUSH cbr = CreateSolidBrush(th->code_bg);
                    FillRect(hdc, &cr, cbr);
                    DeleteObject(cbr);
                    SetTextColor(hdc, th->code_text);
                    TextOutW(hdc, x + 3, *py + 2, p + 1, (int)(ce - (p + 1)));
                }
                x += sz.cx + 6;
                p = ce + 1;
                continue;
            }
        }
        /* Markdown **bold** */
        if (*p == L'*' && p + 1 < eol && p[1] == L'*') {
            const wchar_t *be = p + 2;
            while (be + 1 < eol && !(be[0] == L'*' && be[1] == L'*')) be++;
            if (be + 1 < eol && be > p + 2) {
                SIZE sz = { 0, 0 };
                SelectObject(hdc, rc->f_bold);
                SetTextColor(hdc, th->text);
                GetTextExtentPoint32W(hdc, p + 2, (int)(be - (p + 2)), &sz);
                if (x > x0 && x + sz.cx > max_x) { *py += line_h; x = x0; }
                if (*py + line_h >= area->top && *py <= area->bottom)
                    TextOutW(hdc, x, *py, p + 2, (int)(be - (p + 2)));
                x += sz.cx;
                p = be + 2;
                continue;
            }
        }
        /* Markdown ~~strike~~ */
        if (*p == L'~' && p + 1 < eol && p[1] == L'~') {
            const wchar_t *se = p + 2;
            while (se + 1 < eol && !(se[0] == L'~' && se[1] == L'~')) se++;
            if (se + 1 < eol && se > p + 2) {
                SIZE sz = { 0, 0 };
                SelectObject(hdc, rc->f_strike);
                SetTextColor(hdc, th->text_dim);
                GetTextExtentPoint32W(hdc, p + 2, (int)(se - (p + 2)), &sz);
                if (x > x0 && x + sz.cx > max_x) { *py += line_h; x = x0; }
                if (*py + line_h >= area->top && *py <= area->bottom)
                    TextOutW(hdc, x, *py, p + 2, (int)(se - (p + 2)));
                x += sz.cx;
                p = se + 2;
                continue;
            }
        }
        /* Markdown image ![alt](./_assets/...) */
        if (*p == L'!' && p + 1 < eol && p[1] == L'[') {
            const wchar_t *cb = p + 2;
            while (cb < eol && *cb != L']') cb++;
            if (cb + 2 < eol && cb[1] == L'(') {
                const wchar_t *cp = cb + 2;
                while (cp < eol && *cp != L')') cp++;
                if (cp < eol && cp > cb + 2) {
                    wchar_t imgp[MAX_PATH * 2];
                    size_t plen = (size_t)(cp - (cb + 2));
                    size_t clen = (plen < MAX_PATH * 2 - 1) ? plen : (MAX_PATH * 2 - 1);
                    wchar_t full[MAX_PATH * 2];
                    const ImgSlot *img;
                    memcpy(imgp, cb + 2, clen * sizeof(wchar_t));
                    imgp[clen] = L'\0';
                    img = resolve_local_image_path(st, imgp, full, MAX_PATH * 2) ? load_cached_image(full) : NULL;
                    if (img && img->hbm) {
                        int avail_w = max_x - x0;
                        int dw = img->w, dh = img->h;
                        if (x > x0) { *py += line_h; x = x0; }
                        if (avail_w > 40 && dw > avail_w) { dh = (int)((int64_t)dh * avail_w / dw); dw = avail_w; }
                        if (dh > 320) { dw = (int)((int64_t)dw * 320 / dh); dh = 320; }
                        if (*py + dh >= area->top && *py <= area->bottom) {
                            HDC hImg = CreateCompatibleDC(hdc);
                            HGDIOBJ old = SelectObject(hImg, img->hbm);
                            SetStretchBltMode(hdc, HALFTONE);
                            StretchBlt(hdc, x0, *py + 4, dw, dh, hImg, 0, 0, img->w, img->h, SRCCOPY);
                            SelectObject(hImg, old);
                            DeleteDC(hImg);
                        }
                        *py += dh + 10;
                        x = x0;
                        p = cp + 1;
                        continue;
                    }
                }
            }
        }
        /* Markdown WikiLink [[Title]] or [[Title|Alias]] */
        if (*p == L'[' && p + 1 < eol && p[1] == L'[') {
            const wchar_t *close = p + 2;
            while (close + 1 < eol && !(close[0] == L']' && close[1] == L']')) close++;
            if (close + 1 < eol && close > p + 2) {
                const wchar_t *bar = p + 2;
                wchar_t target[CS_MAX_TITLE], label[CS_MAX_TITLE];
                size_t tlen, llen;
                int exists;
                SIZE sz = { 0, 0 };
                RECT lr;
                while (bar < close && *bar != L'|') bar++;
                tlen = (size_t)(bar - (p + 2));
                if (tlen >= CS_MAX_TITLE) tlen = CS_MAX_TITLE - 1;
                memcpy(target, p + 2, tlen * sizeof(wchar_t));
                target[tlen] = L'\0';
                if (bar < close && bar + 1 < close) {
                    llen = (size_t)(close - (bar + 1));
                    if (llen >= CS_MAX_TITLE) llen = CS_MAX_TITLE - 1;
                    memcpy(label, bar + 1, llen * sizeof(wchar_t));
                    label[llen] = L'\0';
                } else {
                    wcsncpy(label, target, CS_MAX_TITLE - 1);
                    label[CS_MAX_TITLE - 1] = L'\0';
                }
                exists = (cs_store_find(st, target) >= 0);
                SelectObject(hdc, rc->f_body);
                SetTextColor(hdc, exists ? th->link : th->link_missing);
                GetTextExtentPoint32W(hdc, label, (int)wcslen(label), &sz);
                if (x > x0 && x + sz.cx > max_x) { *py += line_h; x = x0; }
                SetRect(&lr, x, *py, x + sz.cx, *py + line_h);
                if (lr.bottom >= area->top && lr.top <= area->bottom) {
                    TextOutW(hdc, x, *py, label, (int)wcslen(label));
                    hit_add(hits, &lr, 1, -1, target);
                }
                x += sz.cx;
                p = close + 2;
                continue;
            }
        }
        if (*p == L'[') {
            const wchar_t *close = p + 1;
            while (close < eol && *close != L']') close++;
            if (close < eol && close > p + 1) {
                /* Markdown [label](url) */
                if (close + 1 < eol && close[1] == L'(') {
                    const wchar_t *cp = close + 2;
                    while (cp < eol && *cp != L')') cp++;
                    if (cp < eol && cp > close + 2) {
                        wchar_t lbl[CS_MAX_TITLE], url[CS_MAX_TITLE];
                        size_t ll = (size_t)(close - (p + 1));
                        size_t ul = (size_t)(cp - (close + 2));
                        SIZE sz = { 0, 0 };
                        RECT lr;
                        if (ll >= CS_MAX_TITLE) ll = CS_MAX_TITLE - 1;
                        if (ul >= CS_MAX_TITLE) ul = CS_MAX_TITLE - 1;
                        memcpy(lbl, p + 1, ll * sizeof(wchar_t)); lbl[ll] = L'\0';
                        memcpy(url, close + 2, ul * sizeof(wchar_t)); url[ul] = L'\0';
                        SelectObject(hdc, rc->f_body);
                        SetTextColor(hdc, th->link);
                        GetTextExtentPoint32W(hdc, lbl, (int)ll, &sz);
                        if (x > x0 && x + sz.cx > max_x) { *py += line_h; x = x0; }
                        SetRect(&lr, x, *py, x + sz.cx, *py + line_h);
                        if (lr.bottom >= area->top && lr.top <= area->bottom) {
                            TextOutW(hdc, x, *py, lbl, (int)ll);
                            hit_add(hits, &lr, 2, -1, url);
                        }
                        x += sz.cx;
                        p = cp + 1;
                        continue;
                    }
                }
                size_t blen = (size_t)(close - (p + 1));
                wchar_t inner[512];
                size_t clen = (blen < 511) ? blen : 511;
                memcpy(inner, p + 1, clen * sizeof(wchar_t));
                inner[clen] = L'\0';

                /* Inline image [./_assets/...] or [C:\path\to\img.png] */
                {
                    wchar_t full[MAX_PATH * 2];
                    if (resolve_local_image_path(st, inner, full, MAX_PATH * 2)) {
                        const ImgSlot *img = load_cached_image(full);
                        if (img && img->hbm) {
                            int avail_w = max_x - x0;
                            int dw = img->w, dh = img->h;
                            if (x > x0) { *py += line_h; x = x0; }
                            if (avail_w > 40 && dw > avail_w) {
                                dh = (int)((int64_t)dh * avail_w / dw);
                                dw = avail_w;
                            }
                            if (dh > 320) {
                                dw = (int)((int64_t)dw * 320 / dh);
                                dh = 320;
                            }
                            if (*py + dh >= area->top && *py <= area->bottom) {
                                HDC hImg = CreateCompatibleDC(hdc);
                                HGDIOBJ old = SelectObject(hImg, img->hbm);
                                SetStretchBltMode(hdc, HALFTONE);
                                StretchBlt(hdc, x0, *py + 4, dw, dh, hImg, 0, 0, img->w, img->h, SRCCOPY);
                                SelectObject(hImg, old);
                                DeleteDC(hImg);
                            }
                            *py += dh + 10;
                            x = x0;
                            p = close + 1;
                            continue;
                        }
                    }
                }

                /* Cosense text decoration: [* bold], [** h2], [*** h1], [/ italic], [- strike], [_ under] */
                if ((inner[0] == L'*' || inner[0] == L'/' || inner[0] == L'-' || inner[0] == L'_') &&
                    wcschr(inner, L' ') != NULL) {
                    const wchar_t *sp = wcschr(inner, L' ');
                    const wchar_t *txt = sp + 1;
                    int stars = 0;
                    HFONT f = rc->f_bold;
                    int rh = line_h;
                    SIZE sz = { 0, 0 };

                    if (inner[0] == L'*') {
                        const wchar_t *q = inner;
                        while (q < sp && *q == L'*') { stars++; q++; }
                        if (stars >= 3) { f = rc->f_h1; rh = 26; }
                        else if (stars == 2) { f = rc->f_h2; rh = 23; }
                        else { f = rc->f_bold; }
                    } else if (inner[0] == L'/') {
                        f = rc->f_italic;
                    } else if (inner[0] == L'-') {
                        f = rc->f_strike;
                    } else if (inner[0] == L'_') {
                        f = rc->f_under;
                    }

                    SelectObject(hdc, f);
                    SetTextColor(hdc, th->text);
                    GetTextExtentPoint32W(hdc, txt, (int)wcslen(txt), &sz);
                    if (x > x0 && x + sz.cx > max_x) { *py += line_h; x = x0; }
                    if (*py + rh >= area->top && *py <= area->bottom) {
                        TextOutW(hdc, x, *py, txt, (int)wcslen(txt));
                    }
                    x += sz.cx;
                    if (rh > line_h) line_h = rh;
                    p = close + 1;
                    continue;
                }

                /* External URL or Internal [Link] */
                {
                    int is_url = (_wcsnicmp(inner, L"http://", 7) == 0 || _wcsnicmp(inner, L"https://", 8) == 0);
                    int exists = is_url ? 1 : (cs_store_find(st, inner) >= 0);
                    SIZE sz = { 0, 0 };
                    RECT lr;

                    SelectObject(hdc, rc->f_body);
                    SetTextColor(hdc, exists ? th->link : th->link_missing);
                    GetTextExtentPoint32W(hdc, inner, (int)wcslen(inner), &sz);
                    if (x > x0 && x + sz.cx > max_x) { *py += line_h; x = x0; }
                    SetRect(&lr, x, *py, x + sz.cx, *py + line_h);
                    if (lr.bottom >= area->top && lr.top <= area->bottom) {
                        TextOutW(hdc, x, *py, inner, (int)wcslen(inner));
                        hit_add(hits, &lr, is_url ? 2 : 1, -1, inner);
                    }
                    x += sz.cx;
                    p = close + 1;
                    continue;
                }
            }
        } else if (*p == L'#' && (p == s || p[-1] == L' ' || p[-1] == L'\t')) {
            const wchar_t *te = p + 1;
            while (te < eol && *te != L' ' && *te != L'\t' && *te != L'[' && *te != L']') te++;
            if (te > p + 1) {
                wchar_t tag[CS_MAX_TITLE];
                size_t tlen = (size_t)(te - (p + 1));
                size_t clen = (tlen < CS_MAX_TITLE - 1) ? tlen : (CS_MAX_TITLE - 1);
                SIZE sz = { 0, 0 };
                RECT lr;
                memcpy(tag, p + 1, clen * sizeof(wchar_t));
                tag[clen] = L'\0';

                SelectObject(hdc, rc->f_body);
                SetTextColor(hdc, th->link);
                GetTextExtentPoint32W(hdc, p, (int)(te - p), &sz);
                if (x > x0 && x + sz.cx > max_x) { *py += line_h; x = x0; }
                SetRect(&lr, x, *py, x + sz.cx, *py + line_h);
                if (lr.bottom >= area->top && lr.top <= area->bottom) {
                    TextOutW(hdc, x, *py, p, (int)(te - p));
                    hit_add(hits, &lr, 1, -1, tag);
                }
                x += sz.cx;
                p = te;
                continue;
            }
        }

        /* Plain text chunk up to next special syntax or wrap boundary */
        {
            const wchar_t *chunk = p;
            SIZE sz = { 0, 0 };
            p++;
            while (p < eol && *p != L'[' && *p != L'`' && *p != L'!' &&
                   !(*p == L'*' && p + 1 < eol && p[1] == L'*') &&
                   !(*p == L'~' && p + 1 < eol && p[1] == L'~') &&
                   !(*p == L'#' && (p[-1] == L' ' || p[-1] == L'\t'))) {
                SelectObject(hdc, rc->f_body);
                GetTextExtentPoint32W(hdc, chunk, (int)(p - chunk + 1), &sz);
                if (x + sz.cx > max_x && p > chunk) break;
                p++;
            }
            SelectObject(hdc, rc->f_body);
            SetTextColor(hdc, th->text);
            GetTextExtentPoint32W(hdc, chunk, (int)(p - chunk), &sz);
            if (x > x0 && x + sz.cx > max_x) { *py += line_h; x = x0; }
            if (*py + line_h >= area->top && *py <= area->bottom) {
                TextOutW(hdc, x, *py, chunk, (int)(p - chunk));
            }
            x += sz.cx;
        }
    }

    *py += line_h + 2;
}

int cs_render_preview(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const wchar_t *text,
    const RECT *area,
    int scroll_y,
    CsHitList *hits)
{
    const CsTheme *th = &rc->th;
    const wchar_t *s = text ? text : L"";
    int pad = 16;
    int y = area->top + pad - scroll_y;
    int max_x = area->right - pad;
    int line_no = 0;
    int in_code = 0;
    int in_fence = 0;
    int code_indent = 0;
    HBRUSH bg_br = CreateSolidBrush(th->card_bg);

    cs_hit_clear(hits);
    FillRect(hdc, area, bg_br);
    DeleteObject(bg_br);
    SetBkMode(hdc, TRANSPARENT);

    while (*s) {
        const wchar_t *eol = s;
        int indent = 0;
        const wchar_t *t;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;

        if (line_no == 0) {
            const wchar_t *ts = s;
            RECT tr = { area->left + pad, y, max_x, y + 36 };
            while (ts < eol && *ts == L'#') ts++;
            if (ts > s && ts < eol && (*ts == L' ' || *ts == L'\t')) {
                while (ts < eol && (*ts == L' ' || *ts == L'\t')) ts++;
            } else {
                ts = s;
            }
            SelectObject(hdc, rc->f_title);
            SetTextColor(hdc, th->text);
            if (tr.bottom >= area->top && tr.top <= area->bottom) {
                DrawTextW(hdc, ts, (int)(eol - ts), &tr, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
                {
                    HPEN sep = CreatePen(PS_SOLID, 1, th->border);
                    HGDIOBJ op = SelectObject(hdc, sep);
                    MoveToEx(hdc, area->left + pad, y + 30, NULL);
                    LineTo(hdc, max_x, y + 30);
                    SelectObject(hdc, op);
                    DeleteObject(sep);
                }
            }
            y += 40;
        } else {
            t = s;
            while (t < eol && (*t == L' ' || *t == L'\t')) {
                indent++;
                t++;
            }
            if ((size_t)(eol - t) >= 3 && t[0] == L'`' && t[1] == L'`' && t[2] == L'`') {
                in_fence = !in_fence;
                y += 6;
            } else if (in_fence) {
                RECT cr = { area->left + pad, y, max_x, y + 19 };
                if (cr.bottom >= area->top && cr.top <= area->bottom) {
                    HBRUSH cbr = CreateSolidBrush(th->code_bg);
                    FillRect(hdc, &cr, cbr);
                    DeleteObject(cbr);
                    SelectObject(hdc, rc->f_code);
                    SetTextColor(hdc, th->code_text);
                    TextOutW(hdc, cr.left + 10, cr.top + 2, s, (int)(eol - s));
                }
                y += 19;
            } else {
            if (in_code && t < eol && indent <= code_indent)
                in_code = 0;

            if (!in_code && (size_t)(eol - t) >= 5 && _wcsnicmp(t, L"code:", 5) == 0) {
                RECT cr = { area->left + pad + indent * 16, y, max_x, y + 22 };
                in_code = 1;
                code_indent = indent;
                if (cr.bottom >= area->top && cr.top <= area->bottom) {
                    HBRUSH cbr = CreateSolidBrush(th->code_bg);
                    FillRect(hdc, &cr, cbr);
                    DeleteObject(cbr);
                    SelectObject(hdc, rc->f_small);
                    SetTextColor(hdc, th->text_dim);
                    TextOutW(hdc, cr.left + 8, cr.top + 3, t, (int)(eol - t));
                }
                y += 22;
            } else if (in_code) {
                RECT cr = { area->left + pad + code_indent * 16, y, max_x, y + 19 };
                if (cr.bottom >= area->top && cr.top <= area->bottom) {
                    HBRUSH cbr = CreateSolidBrush(th->code_bg);
                    FillRect(hdc, &cr, cbr);
                    DeleteObject(cbr);
                    SelectObject(hdc, rc->f_code);
                    SetTextColor(hdc, th->code_text);
                    TextOutW(hdc, cr.left + 10, cr.top + 2, s, (int)(eol - s));
                }
                y += 19;
            } else if (t == eol) {
                y += 12;
            } else if (*t == L'#' && (t + 1 < eol) &&
                       (t[1] == L' ' || (t[1] == L'#' && t + 2 < eol && (t[2] == L' ' || (t[2] == L'#' && t + 3 < eol && t[3] == L' '))))) {
                /* Markdown Heading # / ## / ### */
                int lvl = 0;
                const wchar_t *ht = t;
                HFONT hf;
                int hh;
                while (ht < eol && *ht == L'#' && lvl < 3) { lvl++; ht++; }
                while (ht < eol && *ht == L' ') ht++;
                hf = (lvl == 1) ? rc->f_h1 : (lvl == 2 ? rc->f_h2 : rc->f_bold);
                hh = (lvl == 1) ? 28 : (lvl == 2 ? 25 : 22);
                if (y + hh >= area->top && y <= area->bottom) {
                    RECT hr = { area->left + pad, y, max_x, y + hh };
                    SelectObject(hdc, hf);
                    SetTextColor(hdc, th->text);
                    DrawTextW(hdc, ht, (int)(eol - ht), &hr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                }
                y += hh + 2;
            } else if (*t == L'>') {
                int x0 = area->left + pad + indent * 16;
                int y0 = y;
                const wchar_t *qt = t + 1;
                if (qt < eol && *qt == L' ') qt++;
                draw_inline_runs(hdc, rc, st, qt, eol, x0 + 12, max_x, &y, area, hits);
                if (y >= area->top && y0 <= area->bottom) {
                    RECT bar = { x0 + 2, y0 + 2, x0 + 5, y - 3 };
                    HBRUSH qbr = CreateSolidBrush(th->quote_bar);
                    FillRect(hdc, &bar, qbr);
                    DeleteObject(qbr);
                }
            } else if ((t + 5 < eol) && (*t == L'-' || *t == L'*') && t[1] == L' ' &&
                       t[2] == L'[' && (t[3] == L' ' || t[3] == L'x' || t[3] == L'X') && t[4] == L']' && t[5] == L' ') {
                /* Markdown task list - [ ] / - [x] */
                int x0 = area->left + pad + indent * 16 + 18;
                int checked = (t[3] != L' ');
                if (y + 20 >= area->top && y <= area->bottom) {
                    SelectObject(hdc, rc->f_body);
                    SetTextColor(hdc, checked ? th->card_pin_bar : th->text_dim);
                    TextOutW(hdc, x0 - 16, y, checked ? L"\u2611" : L"\u2610", 1);
                }
                draw_inline_runs(hdc, rc, st, t + 6, eol, x0, max_x, &y, area, hits);
            } else if ((t + 2 <= eol) && (*t == L'-' || *t == L'*') && t[1] == L' ') {
                /* Markdown bullet - item / * item */
                int x0 = area->left + pad + (indent + 1) * 16;
                if (y + 20 >= area->top && y <= area->bottom) {
                    SelectObject(hdc, rc->f_body);
                    SetTextColor(hdc, th->text_dim);
                    TextOutW(hdc, x0 - 12, y, L"\u2022", 1);
                }
                draw_inline_runs(hdc, rc, st, t + 2, eol, x0, max_x, &y, area, hits);
            } else {
                int x0 = area->left + pad + indent * 18;
                if (indent > 0 && y + 20 >= area->top && y <= area->bottom) {
                    SelectObject(hdc, rc->f_body);
                    SetTextColor(hdc, th->text_dim);
                    TextOutW(hdc, x0 - 12, y, L"\u2022", 1);
                }
                draw_inline_runs(hdc, rc, st, t, eol, x0, max_x, &y, area, hits);
            }
            }
        }

        line_no++;
        if (*eol == L'\r' && eol[1] == L'\n') s = eol + 2;
        else if (*eol == L'\r' || *eol == L'\n') s = eol + 1;
        else break;
    }

    return (y + scroll_y - area->top) + pad;
}

/* -------------------------------------------------------------------------
 * 3. Bottom 1-Hop & 2-Hop Link Cards Panel
 * ------------------------------------------------------------------------- */
int cs_render_hops(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const CsHopResult *hops,
    const RECT *area,
    int scroll_y,
    int hover_hit,
    CsHitList *hits)
{
    const CsTheme *th = &rc->th;
    int pad = 10;
    int gap = 8;
    int card_w = 164;
    int card_h = 84;
    int x = area->left + pad;
    int y = area->top + pad - scroll_y;
    int g, i;
    HBRUSH bg_br = CreateSolidBrush(th->panel_bg);

    cs_hit_clear(hits);
    FillRect(hdc, area, bg_br);
    DeleteObject(bg_br);

    /* Top separator line */
    {
        HPEN pen = CreatePen(PS_SOLID, 1, th->border);
        HGDIOBJ op = SelectObject(hdc, pen);
        MoveToEx(hdc, area->left, area->top, NULL);
        LineTo(hdc, area->right, area->top);
        SelectObject(hdc, op);
        DeleteObject(pen);
    }

    SetBkMode(hdc, TRANSPARENT);

    if (!hops || hops->group_cnt == 0) {
        RECT er = *area;
        SelectObject(hdc, rc->f_small);
        SetTextColor(hdc, th->text_dim);
        DrawTextW(hdc, L"\u95A2\u9023\u30DA\u30FC\u30B8\uFF081-hop / 2-hop \u30EA\u30F3\u30AF\uFF09\u306F\u307E\u3060\u3042\u308A\u307E\u305B\u3093\u3002 [[\u30EA\u30F3\u30AF]] \u3067\u306F\u306A\u304F [\u30EA\u30F3\u30AF] \u3084 #\u30BF\u30B0 \u3067\u7E4B\u304C\u308A\u307E\u3059\u3002",
                  -1, &er, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return area->bottom - area->top;
    }

    for (g = 0; g < hops->group_cnt; g++) {
        const CsHopGroup *grp = &hops->groups[g];
        int is_hop1 = (grp->hub[0] == L'\0');
        RECT br;

        if (x + card_w > area->right - pad && x > area->left + pad) {
            x = area->left + pad;
            y += card_h + gap;
        }

        /* Group Header Badge Card (Cosense style) */
        SetRect(&br, x, y, x + 126, y + card_h);
        if (br.bottom >= area->top && br.top <= area->bottom) {
            HBRUSH bbr = CreateSolidBrush(is_hop1 ? th->hop1_badge_bg : th->hub_badge_bg);
            HPEN bpen = CreatePen(PS_SOLID, 1, th->card_border);
            HGDIOBJ ob = SelectObject(hdc, bbr);
            HGDIOBJ op = SelectObject(hdc, bpen);
            RECT tr = { br.left + 8, br.top + 8, br.right - 8, br.bottom - 8 };
            RoundRect(hdc, br.left, br.top, br.right, br.bottom, 6, 6);
            SelectObject(hdc, ob);
            SelectObject(hdc, op);
            DeleteObject(bbr);
            DeleteObject(bpen);

            SelectObject(hdc, rc->f_bold);
            SetTextColor(hdc, is_hop1 ? th->hop1_badge_fg : th->hub_badge_fg);
            if (is_hop1) {
                DrawTextW(hdc, L"Links\n(1-hop)", -1, &tr, DT_LEFT | DT_VCENTER | DT_WORDBREAK);
            } else {
                wchar_t hlbl[CS_MAX_TITLE + 16];
                _snwprintf(hlbl, CS_MAX_TITLE + 15, L"2-hop:\n%ls", grp->hub);
                hlbl[CS_MAX_TITLE + 15] = L'\0';
                DrawTextW(hdc, hlbl, -1, &tr, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);
                hit_add(hits, &br, 1, -1, grp->hub);
            }
        }
        x += 126 + gap;

        /* Linked page cards in this group */
        for (i = 0; i < grp->count; i++) {
            int pidx = grp->page_indices[i];
            const CsPage *p = &st->pages[pidx];
            RECT cr;
            int hit_idx;

            if (x + card_w > area->right - pad) {
                x = area->left + pad;
                y += card_h + gap;
            }
            SetRect(&cr, x, y, x + card_w, y + card_h);
            hit_idx = hits->count;
            if (cr.bottom >= area->top && cr.top <= area->bottom) {
                RECT tr = { cr.left + 8, cr.top + 6, cr.right - 8, cr.top + 38 };
                RECT sr = { cr.left + 8, cr.top + 40, cr.right - 8, cr.bottom - 6 };
                draw_card_box(hdc, th, &cr, (hover_hit == hit_idx), p->pinned);
                SelectObject(hdc, rc->f_bold);
                SetTextColor(hdc, th->text);
                DrawTextW(hdc, p->title, -1, &tr, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);
                if (p->thumb_rel[0]) {
                    wchar_t full[MAX_PATH * 2];
                    const ImgSlot *img = resolve_local_image_path(st, p->thumb_rel, full, MAX_PATH * 2)
                                         ? load_cached_image(full) : NULL;
                    if (img && img->hbm) {
                        int aw = sr.right - sr.left;
                        int ah = sr.bottom - sr.top;
                        double sx = (double)aw / (double)img->w;
                        double sy = (double)ah / (double)img->h;
                        double sc = (sx < sy) ? sx : sy;
                        int dw = (int)(img->w * sc);
                        int dh = (int)(img->h * sc);
                        HDC hImg = CreateCompatibleDC(hdc);
                        HGDIOBJ old = SelectObject(hImg, img->hbm);
                        SetStretchBltMode(hdc, HALFTONE);
                        StretchBlt(hdc, sr.left + (aw - dw) / 2, sr.top + (ah - dh) / 2, dw, dh,
                                   hImg, 0, 0, img->w, img->h, SRCCOPY);
                        SelectObject(hImg, old);
                        DeleteDC(hImg);
                    } else {
                        draw_card_rendered_body(hdc, rc, st, p, &sr);
                    }
                } else {
                    draw_card_rendered_body(hdc, rc, st, p, &sr);
                }
                hit_add(hits, &cr, 0, pidx, p->title);
            }
            x += card_w + gap;
        }

        /* Start next group on a new row */
        x = area->left + pad;
        y += card_h + gap;
    }

    return (y + scroll_y - area->top) + pad;
}

/* -------------------------------------------------------------------------
 * 4. Inline Image Strip for 1-Pane WYSIWYG Mode
 * ------------------------------------------------------------------------- */
static int collect_page_images(const CsStore *st, const wchar_t *text, wchar_t out_paths[][MAX_PATH * 2], int max_out)
{
    const wchar_t *p = text ? text : L"";
    int cnt = 0;

    while (*p && cnt < max_out) {
        if (*p == L'!' && p[1] == L'[') {
            const wchar_t *cb = p + 2;
            while (*cb && *cb != L']' && *cb != L'\r' && *cb != L'\n') cb++;
            if (*cb == L']' && cb[1] == L'(') {
                const wchar_t *cp = cb + 2;
                while (*cp && *cp != L')' && *cp != L'\r' && *cp != L'\n') cp++;
                if (*cp == L')' && cp > cb + 2) {
                    wchar_t tok[MAX_PATH * 2];
                    size_t n = (size_t)(cp - (cb + 2));
                    if (n >= MAX_PATH * 2) n = MAX_PATH * 2 - 1;
                    memcpy(tok, cb + 2, n * sizeof(wchar_t));
                    tok[n] = L'\0';
                    if (resolve_local_image_path(st, tok, out_paths[cnt], MAX_PATH * 2))
                        cnt++;
                    p = cp + 1;
                    continue;
                }
            }
        } else if (*p == L'[' && p[1] != L'[') {
            const wchar_t *ce = p + 1;
            while (*ce && *ce != L']' && *ce != L'\r' && *ce != L'\n') ce++;
            if (*ce == L']' && ce > p + 1) {
                wchar_t tok[MAX_PATH * 2];
                size_t n = (size_t)(ce - (p + 1));
                if (n >= MAX_PATH * 2) n = MAX_PATH * 2 - 1;
                memcpy(tok, p + 1, n * sizeof(wchar_t));
                tok[n] = L'\0';
                if (resolve_local_image_path(st, tok, out_paths[cnt], MAX_PATH * 2))
                    cnt++;
                p = ce + 1;
                continue;
            }
        }
        p++;
    }
    return cnt;
}

int cs_count_page_images(const CsStore *st, const wchar_t *text)
{
    wchar_t tmp[16][MAX_PATH * 2];
    return collect_page_images(st, text, tmp, 16);
}

void cs_render_page_images(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const wchar_t *text,
    const RECT *area,
    CsHitList *hits)
{
    const CsTheme *th = &rc->th;
    wchar_t paths[16][MAX_PATH * 2];
    int cnt, i;
    int pad = 8;
    int x = area->left + pad;
    int max_h = (area->bottom - area->top) - pad * 2;
    HBRUSH bg_br = CreateSolidBrush(th->card_bg);
    HPEN sep = CreatePen(PS_SOLID, 1, th->border);
    HGDIOBJ op;

    cs_hit_clear(hits);
    FillRect(hdc, area, bg_br);
    DeleteObject(bg_br);

    op = SelectObject(hdc, sep);
    MoveToEx(hdc, area->left, area->top, NULL);
    LineTo(hdc, area->right, area->top);
    SelectObject(hdc, op);
    DeleteObject(sep);

    if (max_h < 24) return;
    cnt = collect_page_images(st, text, paths, 16);
    for (i = 0; i < cnt && x < area->right - pad; i++) {
        const ImgSlot *img = load_cached_image(paths[i]);
        if (img && img->hbm && img->w > 0 && img->h > 0) {
            int dh = max_h;
            int dw = (int)((int64_t)img->w * dh / img->h);
            if (dw > 260) {
                dw = 260;
                dh = (int)((int64_t)img->h * dw / img->w);
            }
            if (dw < 16) dw = 16;
            if (dh < 16) dh = 16;
            {
                int y = area->top + pad + (max_h - dh) / 2;
                RECT ir = { x, y, x + dw, y + dh };
                HDC hImg = CreateCompatibleDC(hdc);
                HGDIOBJ old = SelectObject(hImg, img->hbm);
                SetStretchBltMode(hdc, HALFTONE);
                StretchBlt(hdc, ir.left, ir.top, dw, dh, hImg, 0, 0, img->w, img->h, SRCCOPY);
                SelectObject(hImg, old);
                DeleteDC(hImg);

                {
                    HPEN bp = CreatePen(PS_SOLID, 1, th->card_border);
                    HGDIOBJ ob = SelectObject(hdc, GetStockObject(NULL_BRUSH));
                    HGDIOBJ op2 = SelectObject(hdc, bp);
                    Rectangle(hdc, ir.left, ir.top, ir.right, ir.bottom);
                    SelectObject(hdc, ob);
                    SelectObject(hdc, op2);
                    DeleteObject(bp);
                }
                hit_add(hits, &ir, 2, -1, paths[i]);
                x += dw + 10;
            }
        }
    }
}
