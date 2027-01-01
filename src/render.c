#define COBJMACROS
#include "render.h"
#include "math_render.h"
#include "susie_img.h"

#define RTR(rc, ja, en) (((rc) && (rc)->ui_lang) ? (en) : (ja))
#include <wincodec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <time.h>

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
const wchar_t *cs_theme_name(int theme_id)
{
    static const wchar_t *names[CS_THEME_COUNT] = {
        L"\u30E9\u30A4\u30C8 (\u6A19\u6E96)",
        L"\u30C0\u30FC\u30AF (\u6DF1\u591C)",
        L"\u7D19\u30AF\u30EA\u30FC\u30E0 (\u308F\u3089\u534A\u7D19)",
        L"\u30AF\u30E9\u30D5\u30C8\u7D19 (\u30B3\u30EB\u30AF)",
        L"\u62B9\u8336\u30CE\u30FC\u30C8 (\u548C\u7D19)",
        L"\u3055\u304F\u3089\u4FBF\u7B8B",
        L"\u305D\u3089\u8272\u65B9\u773C\u30CE\u30FC\u30C8",
        L"\u30D3\u30BF\u30FC\u30C1\u30E7\u30B3 (\u591C\u30AB\u30D5\u30A7)",
        L"\u30AF\u30E9\u30B7\u30C3\u30AF98 (\u30EC\u30C8\u30ED\u7070)"
    };
    if (theme_id < 0 || theme_id >= CS_THEME_COUNT) theme_id = CS_THEME_LIGHT;
    return names[theme_id];
}

static void apply_theme(CsTheme *th, int theme_id)
{
    memset(th, 0, sizeof(*th));
    switch (theme_id) {
    case CS_THEME_DARK:
        th->is_dark       = 1;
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
        th->pad_bg        = RGB(44, 42, 34);
        th->pad_text      = RGB(238, 234, 218);
        break;
    case CS_THEME_KAMI_CREAM:
        th->is_dark       = 0;
        th->bg            = RGB(241, 233, 213);
        th->panel_bg      = RGB(247, 241, 225);
        th->card_bg       = RGB(253, 249, 238);
        th->card_hover    = RGB(255, 252, 244);
        th->card_border   = RGB(214, 201, 174);
        th->card_pin_bar  = RGB(212, 118, 64);
        th->text          = RGB(64, 52, 38);
        th->text_dim      = RGB(132, 118, 98);
        th->link          = RGB(176, 84, 40);
        th->link_missing  = RGB(196, 98, 92);
        th->code_bg       = RGB(236, 228, 208);
        th->code_text     = RGB(74, 58, 42);
        th->quote_bar     = RGB(194, 172, 136);
        th->hub_badge_bg  = RGB(244, 220, 192);
        th->hub_badge_fg  = RGB(138, 68, 28);
        th->hop1_badge_bg = RGB(224, 236, 204);
        th->hop1_badge_fg = RGB(62, 102, 46);
        th->border        = RGB(210, 196, 168);
        th->pad_bg        = RGB(255, 249, 216);
        th->pad_text      = RGB(58, 46, 32);
        th->grid_line     = RGB(230, 221, 198);
        th->grid_step     = 26;
        break;
    case CS_THEME_KRAFT:
        th->is_dark       = 0;
        th->bg            = RGB(219, 196, 162);
        th->panel_bg      = RGB(232, 214, 186);
        th->card_bg       = RGB(247, 237, 218);
        th->card_hover    = RGB(252, 245, 232);
        th->card_border   = RGB(184, 156, 118);
        th->card_pin_bar  = RGB(186, 82, 54);
        th->text          = RGB(58, 42, 28);
        th->text_dim      = RGB(118, 96, 72);
        th->link          = RGB(148, 68, 32);
        th->link_missing  = RGB(184, 78, 72);
        th->code_bg       = RGB(232, 218, 194);
        th->code_text     = RGB(66, 48, 32);
        th->quote_bar     = RGB(172, 138, 96);
        th->hub_badge_bg  = RGB(238, 206, 168);
        th->hub_badge_fg  = RGB(122, 56, 24);
        th->hop1_badge_bg = RGB(212, 226, 186);
        th->hop1_badge_fg = RGB(58, 94, 42);
        th->border        = RGB(180, 154, 118);
        th->pad_bg        = RGB(250, 238, 204);
        th->pad_text      = RGB(54, 38, 24);
        break;
    case CS_THEME_MATCHA:
        th->is_dark       = 0;
        th->bg            = RGB(226, 237, 224);
        th->panel_bg      = RGB(236, 244, 234);
        th->card_bg       = RGB(248, 252, 246);
        th->card_hover    = RGB(238, 248, 236);
        th->card_border   = RGB(188, 210, 186);
        th->card_pin_bar  = RGB(92, 158, 86);
        th->text          = RGB(38, 56, 42);
        th->text_dim      = RGB(102, 126, 106);
        th->link          = RGB(46, 126, 72);
        th->link_missing  = RGB(188, 92, 78);
        th->code_bg       = RGB(232, 242, 228);
        th->code_text     = RGB(44, 68, 48);
        th->quote_bar     = RGB(144, 182, 142);
        th->hub_badge_bg  = RGB(212, 236, 208);
        th->hub_badge_fg  = RGB(38, 102, 56);
        th->hop1_badge_bg = RGB(236, 238, 198);
        th->hop1_badge_fg = RGB(96, 104, 36);
        th->border        = RGB(186, 206, 184);
        th->pad_bg        = RGB(242, 250, 234);
        th->pad_text      = RGB(36, 54, 40);
        break;
    case CS_THEME_SAKURA:
        th->is_dark       = 0;
        th->bg            = RGB(246, 230, 235);
        th->panel_bg      = RGB(251, 240, 244);
        th->card_bg       = RGB(255, 250, 252);
        th->card_hover    = RGB(255, 242, 246);
        th->card_border   = RGB(228, 198, 208);
        th->card_pin_bar  = RGB(222, 108, 142);
        th->text          = RGB(70, 44, 54);
        th->text_dim      = RGB(142, 108, 120);
        th->link          = RGB(192, 68, 112);
        th->link_missing  = RGB(196, 108, 76);
        th->code_bg       = RGB(246, 234, 238);
        th->code_text     = RGB(82, 50, 62);
        th->quote_bar     = RGB(216, 162, 180);
        th->hub_badge_bg  = RGB(248, 214, 226);
        th->hub_badge_fg  = RGB(154, 48, 86);
        th->hop1_badge_bg = RGB(224, 240, 224);
        th->hop1_badge_fg = RGB(52, 112, 66);
        th->border        = RGB(224, 194, 204);
        th->pad_bg        = RGB(255, 244, 248);
        th->pad_text      = RGB(68, 42, 52);
        break;
    case CS_THEME_SORA:
        th->is_dark       = 0;
        th->bg            = RGB(225, 238, 249);
        th->panel_bg      = RGB(236, 245, 253);
        th->card_bg       = RGB(249, 253, 255);
        th->card_hover    = RGB(236, 247, 255);
        th->card_border   = RGB(182, 208, 230);
        th->card_pin_bar  = RGB(58, 152, 224);
        th->text          = RGB(34, 52, 72);
        th->text_dim      = RGB(102, 124, 146);
        th->link          = RGB(24, 112, 198);
        th->link_missing  = RGB(204, 92, 82);
        th->code_bg       = RGB(232, 242, 250);
        th->code_text     = RGB(36, 62, 88);
        th->quote_bar     = RGB(132, 178, 216);
        th->hub_badge_bg  = RGB(206, 232, 252);
        th->hub_badge_fg  = RGB(24, 88, 156);
        th->hop1_badge_bg = RGB(208, 242, 232);
        th->hop1_badge_fg = RGB(26, 112, 88);
        th->border        = RGB(180, 206, 228);
        th->pad_bg        = RGB(240, 249, 255);
        th->pad_text      = RGB(32, 50, 70);
        th->grid_line     = RGB(206, 226, 244);
        th->grid_step     = 22;
        break;
    case CS_THEME_CHOCO:
        th->is_dark       = 1;
        th->bg            = RGB(34, 26, 23);
        th->panel_bg      = RGB(42, 33, 29);
        th->card_bg       = RGB(52, 41, 36);
        th->card_hover    = RGB(66, 52, 45);
        th->card_border   = RGB(86, 68, 58);
        th->card_pin_bar  = RGB(224, 154, 78);
        th->text          = RGB(238, 226, 212);
        th->text_dim      = RGB(172, 152, 134);
        th->link          = RGB(242, 178, 102);
        th->link_missing  = RGB(226, 124, 108);
        th->code_bg       = RGB(28, 21, 18);
        th->code_text     = RGB(228, 208, 180);
        th->quote_bar     = RGB(142, 106, 78);
        th->hub_badge_bg  = RGB(96, 66, 44);
        th->hub_badge_fg  = RGB(252, 228, 198);
        th->hop1_badge_bg = RGB(62, 92, 68);
        th->hop1_badge_fg = RGB(220, 244, 222);
        th->border        = RGB(80, 63, 54);
        th->pad_bg        = RGB(58, 46, 38);
        th->pad_text      = RGB(242, 230, 212);
        break;
    case CS_THEME_CLASSIC98:
        th->is_dark       = 0;
        th->bg            = RGB(196, 196, 192);
        th->panel_bg      = RGB(212, 208, 200);
        th->card_bg       = RGB(255, 255, 255);
        th->card_hover    = RGB(242, 246, 255);
        th->card_border   = RGB(128, 128, 128);
        th->card_pin_bar  = RGB(0, 128, 128);
        th->text          = RGB(0, 0, 0);
        th->text_dim      = RGB(96, 96, 96);
        th->link          = RGB(0, 0, 160);
        th->link_missing  = RGB(168, 32, 32);
        th->code_bg       = RGB(236, 234, 228);
        th->code_text     = RGB(0, 0, 0);
        th->quote_bar     = RGB(128, 128, 128);
        th->hub_badge_bg  = RGB(0, 0, 128);
        th->hub_badge_fg  = RGB(255, 255, 255);
        th->hop1_badge_bg = RGB(0, 128, 128);
        th->hop1_badge_fg = RGB(255, 255, 255);
        th->border        = RGB(128, 128, 128);
        th->pad_bg        = RGB(255, 255, 204);
        th->pad_text      = RGB(0, 0, 0);
        break;
    default: /* CS_THEME_LIGHT */
        th->is_dark       = 0;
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
        th->pad_bg        = RGB(255, 252, 232);
        th->pad_text      = RGB(40, 36, 24);
        break;
    }
}

static HFONT make_font(const wchar_t *face, int h, int weight, int italic, int under, int strike)
{
    return CreateFontW(-h, 0, 0, 0, weight, italic ? TRUE : FALSE,
                       under ? TRUE : FALSE, strike ? TRUE : FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

void cs_render_init(CsRenderCtx *rc, int theme_id)
{
    const wchar_t *ui = L"Meiryo UI";
    const wchar_t *mono = L"Consolas";
    memset(rc, 0, sizeof(*rc));
    if (theme_id < 0 || theme_id >= CS_THEME_COUNT) theme_id = CS_THEME_LIGHT;
    rc->theme_id = theme_id;
    apply_theme(&rc->th, theme_id);
    rc->dark_mode = rc->th.is_dark;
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

void cs_render_set_theme(CsRenderCtx *rc, int theme_id)
{
    if (theme_id < 0 || theme_id >= CS_THEME_COUNT) theme_id = CS_THEME_LIGHT;
    rc->theme_id = theme_id;
    apply_theme(&rc->th, theme_id);
    rc->dark_mode = rc->th.is_dark;
}

void cs_render_set_dark(CsRenderCtx *rc, int dark_mode)
{
    cs_render_set_theme(rc, dark_mode ? CS_THEME_DARK : CS_THEME_LIGHT);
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
    math_render_cleanup();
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
        wcsncpy(it->target, target, MAX_PATH * 2 - 1);
        it->target[MAX_PATH * 2 - 1] = L'\0';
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

static COLORREF blend_rgb(COLORREF c1, COLORREF c2, int num, int den)
{
    int r = (GetRValue(c1) * (den - num) + GetRValue(c2) * num) / den;
    int g = (GetGValue(c1) * (den - num) + GetGValue(c2) * num) / den;
    int b = (GetBValue(c1) * (den - num) + GetBValue(c2) * num) / den;
    return RGB(r, g, b);
}

static void draw_card_box(HDC hdc, const CsRenderCtx *rc, const RECT *r, int hovered, int pinned)
{
    const CsTheme *th = &rc->th;
    RECT cr = *r;

    if (rc->bevel_style) {
        COLORREF hi  = th->is_dark ? blend_rgb(th->card_bg, RGB(255, 255, 255), 35, 100) : RGB(255, 255, 255);
        COLORREF lo1 = th->is_dark ? RGB(10, 10, 14) : blend_rgb(th->card_border, RGB(0, 0, 0), 42, 100);
        COLORREF lo2 = th->is_dark ? blend_rgb(th->card_bg, RGB(0, 0, 0), 45, 100) : th->card_border;
        HBRUSH br = CreateSolidBrush(hovered ? th->card_hover : th->card_bg);
        HPEN p_hi  = CreatePen(PS_SOLID, 1, hi);
        HPEN p_lo1 = CreatePen(PS_SOLID, 1, hovered ? th->link : lo1);
        HPEN p_lo2 = CreatePen(PS_SOLID, 1, lo2);
        HGDIOBJ op;

        FillRect(hdc, &cr, br);
        DeleteObject(br);

        /* Outer raised 3D bevel */
        op = SelectObject(hdc, p_hi);
        MoveToEx(hdc, cr.left, cr.bottom - 1, NULL);
        LineTo(hdc, cr.left, cr.top);
        LineTo(hdc, cr.right - 1, cr.top);

        SelectObject(hdc, p_lo1);
        MoveToEx(hdc, cr.right - 1, cr.top, NULL);
        LineTo(hdc, cr.right - 1, cr.bottom - 1);
        LineTo(hdc, cr.left - 1, cr.bottom - 1);

        /* Inner bevel */
        SelectObject(hdc, p_lo2);
        MoveToEx(hdc, cr.right - 2, cr.top + 1, NULL);
        LineTo(hdc, cr.right - 2, cr.bottom - 2);
        LineTo(hdc, cr.left, cr.bottom - 2);

        SelectObject(hdc, op);
        DeleteObject(p_hi);
        DeleteObject(p_lo1);
        DeleteObject(p_lo2);

        if (pinned) {
            RECT bar = { cr.left + 2, cr.top + 2, cr.right - 2, cr.top + 6 };
            HBRUSH pbr = CreateSolidBrush(th->card_pin_bar);
            FillRect(hdc, &bar, pbr);
            DeleteObject(pbr);
        }
        return;
    }

    {
        COLORREF sh1 = blend_rgb(th->bg, th->is_dark ? RGB(0, 0, 0) : RGB(40, 48, 64), th->is_dark ? 45 : 14, 100);
        COLORREF sh2 = blend_rgb(th->bg, th->is_dark ? RGB(0, 0, 0) : RGB(40, 48, 64), th->is_dark ? 25 : 7, 100);
        HBRUSH br_s2 = CreateSolidBrush(sh2);
        HBRUSH br_s1 = CreateSolidBrush(sh1);
        HPEN pen_s2 = CreatePen(PS_SOLID, 1, sh2);
        HPEN pen_s1 = CreatePen(PS_SOLID, 1, sh1);
        HBRUSH br = CreateSolidBrush(hovered ? th->card_hover : th->card_bg);
        HPEN pen = CreatePen(PS_SOLID, hovered ? 2 : 1, hovered ? th->link : th->card_border);
        HGDIOBJ ob, op;

        if (hovered) {
            OffsetRect(&cr, 0, -1);
        }

        /* Soft 2-step drop shadow */
        ob = SelectObject(hdc, br_s2);
        op = SelectObject(hdc, pen_s2);
        RoundRect(hdc, cr.left + 2, cr.top + (hovered ? 4 : 3), cr.right + 3, cr.bottom + (hovered ? 5 : 4), 10, 10);
        SelectObject(hdc, br_s1);
        SelectObject(hdc, pen_s1);
        RoundRect(hdc, cr.left + 1, cr.top + (hovered ? 2 : 2), cr.right + 2, cr.bottom + (hovered ? 3 : 2), 10, 10);

        /* Main card surface */
        SelectObject(hdc, br);
        SelectObject(hdc, pen);
        RoundRect(hdc, cr.left, cr.top, cr.right, cr.bottom, 10, 10);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(br_s2);
        DeleteObject(br_s1);
        DeleteObject(pen_s2);
        DeleteObject(pen_s1);
        DeleteObject(br);
        DeleteObject(pen);

        if (pinned) {
            RECT bar = { cr.left + 6, cr.top + 1, cr.right - 6, cr.top + 5 };
            HBRUSH pbr = CreateSolidBrush(th->card_pin_bar);
            HPEN ppen = CreatePen(PS_SOLID, 1, th->card_pin_bar);
            ob = SelectObject(hdc, pbr);
            op = SelectObject(hdc, ppen);
            RoundRect(hdc, bar.left, bar.top, bar.right, bar.bottom, 3, 3);
            SelectObject(hdc, ob);
            SelectObject(hdc, op);
            DeleteObject(pbr);
            DeleteObject(ppen);
        }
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

    if (th->grid_step > 0 && th->grid_line != 0) {
        HPEN gp = CreatePen(PS_SOLID, 1, th->grid_line);
        HGDIOBJ op = SelectObject(hdc, gp);
        int gx, gy;
        int off_y = scroll_y % th->grid_step;
        for (gy = area->top - off_y; gy < area->bottom; gy += th->grid_step) {
            if (gy >= area->top) {
                MoveToEx(hdc, area->left, gy, NULL);
                LineTo(hdc, area->right, gy);
            }
        }
        if (rc->theme_id == CS_THEME_SORA) {
            for (gx = area->left; gx < area->right; gx += th->grid_step) {
                MoveToEx(hdc, gx, area->top, NULL);
                LineTo(hdc, gx, area->bottom);
            }
        }
        SelectObject(hdc, op);
        DeleteObject(gp);
    }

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
            int hov = (indices[i] == hover_idx);
            int dy = hov ? -1 : 0;
            RECT tr = { cr.left + 12, cr.top + 11 + dy, cr.right - 12, cr.top + 48 + dy };
            RECT sr = { cr.left + 12, cr.top + 55 + dy, cr.right - 12, cr.bottom - 26 + dy };
            RECT fr = { cr.left + 12, cr.bottom - 23 + dy, cr.right - 12, cr.bottom - 7 + dy };
            int lcnt = p->link_cnt + p->backlink_cnt;
            wchar_t meta[64], dbuf[32];

            draw_card_box(hdc, rc, &cr, hov, p->pinned);

            SelectObject(hdc, rc->f_bold);
            SetTextColor(hdc, hov ? th->link : th->text);
            DrawTextW(hdc, p->title, -1, &tr, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);

            /* Subtle header divider line */
            {
                HPEN dp = CreatePen(PS_SOLID, 1, blend_rgb(th->card_bg, th->card_border, 45, 100));
                HGDIOBJ op = SelectObject(hdc, dp);
                MoveToEx(hdc, cr.left + 12, cr.top + 50 + dy, NULL);
                LineTo(hdc, cr.right - 12, cr.top + 50 + dy);
                SelectObject(hdc, op);
                DeleteObject(dp);
            }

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

            /* Footer: left date, right pill link badge */
            SelectObject(hdc, rc->f_small);
            {
                time_t tt = (time_t)p->updated;
                struct tm *tmv = localtime(&tt);
                if (tmv) {
                    _snwprintf(dbuf, 31, L"%ls%02d/%02d", p->pinned ? L"\u2605 " : L"",
                               tmv->tm_mon + 1, tmv->tm_mday);
                    dbuf[31] = L'\0';
                    SetTextColor(hdc, p->pinned ? th->card_pin_bar : th->text_dim);
                    DrawTextW(hdc, dbuf, -1, &fr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                }
            }
            _snwprintf(meta, 63, L"%d links", lcnt);
            meta[63] = L'\0';
            if (lcnt > 0) {
                SIZE sz = { 0, 0 };
                RECT br;
                HBRUSH bbr = CreateSolidBrush(th->hub_badge_bg);
                HPEN bpn = CreatePen(PS_SOLID, 1, th->hub_badge_bg);
                HGDIOBJ ob = SelectObject(hdc, bbr);
                HGDIOBJ op = SelectObject(hdc, bpn);
                GetTextExtentPoint32W(hdc, meta, (int)wcslen(meta), &sz);
                SetRect(&br, fr.right - sz.cx - 12, fr.top, fr.right, fr.bottom);
                RoundRect(hdc, br.left, br.top, br.right, br.bottom, 8, 8);
                SelectObject(hdc, ob);
                SelectObject(hdc, op);
                DeleteObject(bbr);
                DeleteObject(bpn);
                SetTextColor(hdc, th->hub_badge_fg);
                DrawTextW(hdc, meta, -1, &br, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            } else {
                SetTextColor(hdc, th->text_dim);
                DrawTextW(hdc, meta, -1, &fr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            }

            hit_add(hits, &cr, 0, indices[i], p->title);
        }
    }

    {
        int rows = (count + cols - 1) / cols;
        return pad * 2 + rows * (card_h + gap);
    }
}

/* -------------------------------------------------------------------------
 * 1b. Compact Title List View (Home alternative to Card Grid)
 * ------------------------------------------------------------------------- */
int cs_render_title_list(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const int *indices,
    int count,
    const RECT *area,
    int scroll_y,
    int hover_idx,
    int sort_mode,
    CsHitList *hits)
{
    const CsTheme *th = &rc->th;
    int cw = area->right - area->left;
    int hdr_h = 26;
    int row_h = 28;
    int date_w = 114;
    int link_w = 54;
    int title_w;
    int i;
    HBRUSH bg_br = CreateSolidBrush(th->bg);
    HBRUSH hdr_br = CreateSolidBrush(th->panel_bg);
    HBRUSH row_br = CreateSolidBrush(th->card_bg);
    HBRUSH hov_br = CreateSolidBrush(th->card_hover);
    HPEN sep_pen = CreatePen(PS_SOLID, 1, th->border);
    HGDIOBJ old_p;

    cs_hit_clear(hits);
    FillRect(hdc, area, bg_br);
    DeleteObject(bg_br);
    SetBkMode(hdc, TRANSPARENT);

    title_w = (cw - date_w - link_w - 32) * 38 / 100;
    if (title_w < 140) title_w = 140;
    if (title_w > 340) title_w = 340;

    /* Sticky header row */
    {
        RECT hr = { area->left, area->top, area->right, area->top + hdr_h };
        RECT c1 = { area->left + 12, hr.top, area->left + 12 + title_w, hr.bottom };
        RECT c2 = { c1.right + 10, hr.top, area->right - date_w - link_w - 16, hr.bottom };
        RECT c3 = { area->right - date_w - link_w - 10, hr.top, area->right - date_w - 10, hr.bottom };
        RECT c4 = { area->right - date_w - 6, hr.top, area->right - 10, hr.bottom };
        const wchar_t *date_hdr = (sort_mode == CS_SORT_ACCESSED) ? RTR(rc, L"\u6700\u7D42\u95B2\u89A7", L"Accessed")
                                : (sort_mode == CS_SORT_CREATED)  ? RTR(rc, L"\u4F5C\u6210\u65E5\u6642", L"Created")
                                                                  : RTR(rc, L"\u66F4\u65B0\u65E5\u6642", L"Updated");
        FillRect(hdc, &hr, hdr_br);
        old_p = SelectObject(hdc, sep_pen);
        MoveToEx(hdc, area->left, hr.bottom - 1, NULL);
        LineTo(hdc, area->right, hr.bottom - 1);
        SelectObject(hdc, old_p);

        SelectObject(hdc, rc->f_small);
        SetTextColor(hdc, th->text_dim);
        DrawTextW(hdc, RTR(rc, L"\u30BF\u30A4\u30C8\u30EB", L"Title"), -1, &c1, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        if (c2.right > c2.left + 40)
            DrawTextW(hdc, RTR(rc, L"\u629C\u7C8B", L"Snippet"), -1, &c2, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawTextW(hdc, RTR(rc, L"\u30EA\u30F3\u30AF", L"Links"), -1, &c3, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        DrawTextW(hdc, date_hdr, -1, &c4, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }

    if (count == 0) {
        RECT er = { area->left, area->top + hdr_h, area->right, area->bottom };
        SelectObject(hdc, rc->f_body);
        SetTextColor(hdc, th->text_dim);
        DrawTextW(hdc, RTR(rc,
                  L"\u30DA\u30FC\u30B8\u304C\u3042\u308A\u307E\u305B\u3093\u3002\u4E0A\u90E8\u306E\u300C+ \u65B0\u898F\u300D\u307E\u305F\u306F Ctrl+N \u3067\u4F5C\u6210\u3067\u304D\u307E\u3059\u3002",
                  L"No pages yet. Click '+' or press Ctrl+N to create a new note."),
                  -1, &er, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DeleteObject(hdr_br);
        DeleteObject(row_br);
        DeleteObject(hov_br);
        DeleteObject(sep_pen);
        return area->bottom - area->top;
    }

    {
        int sav = SaveDC(hdc);
        IntersectClipRect(hdc, area->left, area->top + hdr_h, area->right, area->bottom);
        for (i = 0; i < count; i++) {
            int y = area->top + hdr_h + i * row_h - scroll_y;
            RECT rr = { area->left, y, area->right, y + row_h };
            const CsPage *p = &st->pages[indices[i]];
            if (rr.bottom < area->top + hdr_h) continue;
            if (rr.top > area->bottom) break;

            if (indices[i] == hover_idx) {
                FillRect(hdc, &rr, hov_br);
            } else if ((i & 1) == 0) {
                FillRect(hdc, &rr, row_br);
            }

            if (p->pinned) {
                RECT bar = { area->left, rr.top + 2, area->left + 4, rr.bottom - 2 };
                HBRUSH pbr = CreateSolidBrush(th->card_pin_bar);
                FillRect(hdc, &bar, pbr);
                DeleteObject(pbr);
            }

            old_p = SelectObject(hdc, sep_pen);
            MoveToEx(hdc, area->left, rr.bottom - 1, NULL);
            LineTo(hdc, area->right, rr.bottom - 1);
            SelectObject(hdc, old_p);

            {
                RECT c1 = { area->left + 12, rr.top, area->left + 12 + title_w, rr.bottom };
                RECT c2 = { c1.right + 10, rr.top, area->right - date_w - link_w - 16, rr.bottom };
                RECT c3 = { area->right - date_w - link_w - 10, rr.top, area->right - date_w - 10, rr.bottom };
                RECT c4 = { area->right - date_w - 6, rr.top, area->right - 10, rr.bottom };
                wchar_t tbuf[CS_MAX_TITLE + 8];
                wchar_t lbuf[32], dbuf[32];
                int64_t ts = (sort_mode == CS_SORT_ACCESSED && p->last_accessed > 0) ? p->last_accessed
                           : (sort_mode == CS_SORT_CREATED) ? p->created
                                                            : p->updated;
                time_t tt = (time_t)ts;
                struct tm *tmv = localtime(&tt);

                if (p->pinned) {
                    _snwprintf(tbuf, CS_MAX_TITLE + 7, L"\u2605 %ls", p->title);
                } else {
                    wcsncpy(tbuf, p->title, CS_MAX_TITLE + 7);
                }
                tbuf[CS_MAX_TITLE + 7] = L'\0';

                SelectObject(hdc, rc->f_bold);
                SetTextColor(hdc, indices[i] == hover_idx ? th->link : th->text);
                DrawTextW(hdc, tbuf, -1, &c1, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                if (c2.right > c2.left + 40 && p->snippet[0]) {
                    SelectObject(hdc, rc->f_small);
                    SetTextColor(hdc, th->text_dim);
                    DrawTextW(hdc, p->snippet, -1, &c2, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                }

                SelectObject(hdc, rc->f_small);
                SetTextColor(hdc, (p->link_cnt + p->backlink_cnt > 0) ? th->link : th->text_dim);
                _snwprintf(lbuf, 31, L"%d", p->link_cnt + p->backlink_cnt);
                lbuf[31] = L'\0';
                DrawTextW(hdc, lbuf, -1, &c3, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

                SetTextColor(hdc, th->text_dim);
                if (sort_mode == CS_SORT_ACCESSED && p->last_accessed <= 0) {
                    wcscpy(dbuf, L"-");
                } else if (tmv) {
                    _snwprintf(dbuf, 31, L"%04d-%02d-%02d %02d:%02d",
                               tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday,
                               tmv->tm_hour, tmv->tm_min);
                    dbuf[31] = L'\0';
                } else {
                    dbuf[0] = L'\0';
                }
                DrawTextW(hdc, dbuf, -1, &c4, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            }

            hit_add(hits, &rr, 0, indices[i], p->title);
        }
        RestoreDC(hdc, sav);
    }

    DeleteObject(hdr_br);
    DeleteObject(row_br);
    DeleteObject(hov_br);
    DeleteObject(sep_pen);
    return hdr_h + count * row_h + 12;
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
    int extra_down = 0;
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
        /* Cosense inline math [$ ... ] */
        if (*p == L'[' && p + 2 < eol && p[1] == L'$' && p[2] == L' ') {
            const wchar_t *ms = p + 3;
            const wchar_t *me = ms;
            int depth = 0;
            while (me < eol) {
                if (*me == L'[') depth++;
                else if (*me == L']') {
                    if (depth == 0) break;
                    depth--;
                }
                me++;
            }
            if (me < eol && me > ms) {
                MathBox mb = math_measure(hdc, ms, (int)(me - ms), 16, 0);
                int base_y;
                if (x > x0 && x + mb.width + 4 > max_x) { *py += line_h + extra_down; extra_down = 0; x = x0; }
                if (mb.ascent > 15) *py += (mb.ascent - 15);
                base_y = *py + 15;
                if (base_y + mb.descent >= area->top && base_y - mb.ascent <= area->bottom)
                    math_draw(hdc, ms, (int)(me - ms), x + 2, base_y, 16, 0, th->text);
                if (mb.descent > 6 && mb.descent - 6 > extra_down) extra_down = mb.descent - 6;
                x += mb.width + 4;
                p = me + 1;
                continue;
            }
        }
        /* Markdown inline math $...$ (not $$ and not followed by whitespace) */
        if (*p == L'$' && p + 1 < eol && p[1] != L'$' && !iswspace(p[1])) {
            const wchar_t *ms = p + 1;
            const wchar_t *me = ms;
            while (me < eol) {
                if (*me == L'$' && me > ms && me[-1] != L'\\' && !iswspace(me[-1]))
                    break;
                me++;
            }
            if (me < eol && me > ms) {
                MathBox mb = math_measure(hdc, ms, (int)(me - ms), 16, 0);
                int base_y;
                if (x > x0 && x + mb.width + 4 > max_x) { *py += line_h + extra_down; extra_down = 0; x = x0; }
                if (mb.ascent > 15) *py += (mb.ascent - 15);
                base_y = *py + 15;
                if (base_y + mb.descent >= area->top && base_y - mb.ascent <= area->bottom)
                    math_draw(hdc, ms, (int)(me - ms), x + 2, base_y, 16, 0, th->text);
                if (mb.descent > 6 && mb.descent - 6 > extra_down) extra_down = mb.descent - 6;
                x += mb.width + 4;
                p = me + 1;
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
                            RECT ir = { x0, *py + 4, x0 + dw, *py + 4 + dh };
                            HDC hImg = CreateCompatibleDC(hdc);
                            HGDIOBJ old = SelectObject(hImg, img->hbm);
                            SetStretchBltMode(hdc, HALFTONE);
                            StretchBlt(hdc, x0, *py + 4, dw, dh, hImg, 0, 0, img->w, img->h, SRCCOPY);
                            SelectObject(hImg, old);
                            DeleteDC(hImg);
                            hit_add(hits, &ir, 3, -1, full);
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
                                RECT ir = { x0, *py + 4, x0 + dw, *py + 4 + dh };
                                HDC hImg = CreateCompatibleDC(hdc);
                                HGDIOBJ old = SelectObject(hImg, img->hbm);
                                SetStretchBltMode(hdc, HALFTONE);
                                StretchBlt(hdc, x0, *py + 4, dw, dh, hImg, 0, 0, img->w, img->h, SRCCOPY);
                                SelectObject(hImg, old);
                                DeleteDC(hImg);
                                hit_add(hits, &ir, 3, -1, full);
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

                /* External URL, Local File Path, or Internal [Link] */
                {
                    int is_url = (_wcsnicmp(inner, L"http://", 7) == 0 || _wcsnicmp(inner, L"https://", 8) == 0);
                    int is_fpath = ((iswalpha(inner[0]) && inner[1] == L':' && (inner[2] == L'\\' || inner[2] == L'/')) ||
                                    (inner[0] == L'\\' && inner[1] == L'\\') ||
                                    _wcsnicmp(inner, L"file://", 7) == 0);
                    int exists = (is_url || is_fpath) ? 1 : (cs_store_find(st, inner) >= 0);
                    SIZE sz = { 0, 0 };
                    RECT lr;

                    SelectObject(hdc, is_fpath ? rc->f_under : rc->f_body);
                    SetTextColor(hdc, exists ? th->link : th->link_missing);
                    GetTextExtentPoint32W(hdc, inner, (int)wcslen(inner), &sz);
                    if (x > x0 && x + sz.cx > max_x) { *py += line_h; x = x0; }
                    SetRect(&lr, x, *py, x + sz.cx, *py + line_h);
                    if (lr.bottom >= area->top && lr.top <= area->bottom) {
                        TextOutW(hdc, x, *py, inner, (int)wcslen(inner));
                        hit_add(hits, &lr, is_fpath ? 4 : (is_url ? 2 : 1), -1, inner);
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
            while (p < eol && *p != L'[' && *p != L'`' && *p != L'!' && *p != L'$' &&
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
            if (x > x0 && x + sz.cx > max_x) { *py += line_h + extra_down; extra_down = 0; x = x0; }
            if (*py + line_h >= area->top && *py <= area->bottom) {
                TextOutW(hdc, x, *py, chunk, (int)(p - chunk));
            }
            x += sz.cx;
        }
    }

    *py += line_h + extra_down + 2;
}

/* -------------------------------------------------------------------------
 * Preview Table Renderer (Markdown pipe tables & Cosense table: blocks)
 * ------------------------------------------------------------------------- */
#define PTBL_MAX_ROWS 64
#define PTBL_MAX_COLS 16
#define PTBL_CELL_CAP 128

typedef struct PreviewTable {
    wchar_t cells[PTBL_MAX_ROWS][PTBL_MAX_COLS][PTBL_CELL_CAP];
    int     align[PTBL_MAX_COLS]; /* 0=left, 1=center, 2=right */
    int     rows;
    int     cols;
    int     has_header;
} PreviewTable;

static int is_md_table_sep_line(const wchar_t *t, const wchar_t *eol, int *align_out, int max_cols)
{
    const wchar_t *p = t;
    int has_dash = 0, has_pipe = 0, col = 0;
    if (!t || t >= eol) return 0;
    while (p < eol) {
        if (*p == L'|') has_pipe = 1;
        else if (*p == L'-') has_dash = 1;
        else if (*p != L':' && *p != L' ' && *p != L'\t') return 0;
        p++;
    }
    if (!has_dash || !has_pipe) return 0;
    if (align_out && max_cols > 0) {
        const wchar_t *s = t;
        if (*s == L'|') s++;
        while (s < eol && col < max_cols) {
            const wchar_t *bar = s;
            const wchar_t *a, *b;
            while (bar < eol && *bar != L'|') bar++;
            a = s; b = bar;
            while (a < b && iswspace(*a)) a++;
            while (b > a && iswspace(b[-1])) b--;
            if (b > a) {
                int lc = (*a == L':'), rc = (b[-1] == L':');
                align_out[col++] = (lc && rc) ? 1 : (rc ? 2 : 0);
            }
            s = (bar < eol) ? (bar + 1) : eol;
        }
    }
    return 1;
}

static int parse_md_table_row(const wchar_t *t, const wchar_t *eol, wchar_t out_cells[PTBL_MAX_COLS][PTBL_CELL_CAP])
{
    const wchar_t *s = t;
    const wchar_t *end = eol;
    int col = 0;
    while (s < end && iswspace(*s)) s++;
    while (end > s && iswspace(end[-1])) end--;
    if (s < end && *s == L'|') s++;
    if (end > s && end[-1] == L'|') end--;
    while (s <= end && col < PTBL_MAX_COLS) {
        const wchar_t *bar = s;
        const wchar_t *a, *b;
        size_t clen;
        while (bar < end && *bar != L'|') bar++;
        a = s; b = bar;
        while (a < b && iswspace(*a)) a++;
        while (b > a && iswspace(b[-1])) b--;
        clen = (size_t)(b - a);
        if (clen >= PTBL_CELL_CAP) clen = PTBL_CELL_CAP - 1;
        if (clen > 0) memcpy(out_cells[col], a, clen * sizeof(wchar_t));
        out_cells[col][clen] = L'\0';
        col++;
        if (bar >= end) break;
        s = bar + 1;
    }
    return col;
}

static void draw_preview_table(HDC hdc, const CsRenderCtx *rc, const PreviewTable *tbl,
                               int x0, int max_x, int *py, const RECT *area)
{
    const CsTheme *th = &rc->th;
    int col_w[PTBL_MAX_COLS] = { 0 };
    int r, c, total_w = 0, avail_w = max_x - x0;
    int row_h = 26;
    int y = *py + 4;
    HBRUSH hdr_br, alt_br, cell_br;
    HPEN pen;
    HGDIOBJ op, of;
    COLORREF hdr_col = blend_rgb(th->panel_bg, th->link, th->is_dark ? 22 : 12, 100);

    if (!tbl || tbl->rows <= 0 || tbl->cols <= 0 || avail_w < 60) return;

    /* Measure natural column widths */
    of = SelectObject(hdc, rc->f_bold);
    for (c = 0; c < tbl->cols; c++) {
        col_w[c] = 44;
        for (r = 0; r < tbl->rows; r++) {
            SIZE sz = { 0, 0 };
            const wchar_t *txt = tbl->cells[r][c];
            if (txt[0]) {
                SelectObject(hdc, (r == 0 && tbl->has_header) ? rc->f_bold : rc->f_body);
                GetTextExtentPoint32W(hdc, txt, (int)wcslen(txt), &sz);
                if (sz.cx + 18 > col_w[c]) col_w[c] = sz.cx + 18;
            }
        }
        total_w += col_w[c];
    }
    SelectObject(hdc, of);

    if (total_w > avail_w) {
        int sum = 0;
        for (c = 0; c < tbl->cols; c++) {
            col_w[c] = (col_w[c] * avail_w) / total_w;
            if (col_w[c] < 36) col_w[c] = 36;
            sum += col_w[c];
        }
        total_w = (sum < avail_w) ? sum : avail_w;
    }

    hdr_br  = CreateSolidBrush(hdr_col);
    alt_br  = CreateSolidBrush(th->panel_bg);
    cell_br = CreateSolidBrush(th->card_bg);
    pen     = CreatePen(PS_SOLID, 1, th->border);

    for (r = 0; r < tbl->rows; r++) {
        int ry = y + r * row_h;
        RECT rr = { x0, ry, x0 + total_w, ry + row_h };
        if (rr.bottom >= area->top && rr.top <= area->bottom) {
            int cx = x0;
            FillRect(hdc, &rr, (r == 0 && tbl->has_header) ? hdr_br : ((r & 1) ? cell_br : alt_br));
            op = SelectObject(hdc, pen);
            MoveToEx(hdc, rr.left, rr.top, NULL); LineTo(hdc, rr.right, rr.top);
            if (r == tbl->rows - 1) {
                MoveToEx(hdc, rr.left, rr.bottom, NULL); LineTo(hdc, rr.right, rr.bottom);
            }
            of = SelectObject(hdc, (r == 0 && tbl->has_header) ? rc->f_bold : rc->f_body);
            SetTextColor(hdc, th->text);
            for (c = 0; c < tbl->cols; c++) {
                int cw = col_w[c];
                RECT cr = { cx + 6, ry, cx + cw - 6, ry + row_h };
                UINT fmt = DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS |
                           (tbl->align[c] == 2 ? DT_RIGHT : (tbl->align[c] == 1 ? DT_CENTER : DT_LEFT));
                MoveToEx(hdc, cx, ry, NULL); LineTo(hdc, cx, ry + row_h);
                if (cr.right > cr.left && tbl->cells[r][c][0])
                    DrawTextW(hdc, tbl->cells[r][c], -1, &cr, fmt);
                cx += cw;
            }
            MoveToEx(hdc, rr.right, ry, NULL); LineTo(hdc, rr.right, ry + row_h);
            SelectObject(hdc, of);
            SelectObject(hdc, op);
        }
    }

    DeleteObject(hdr_br);
    DeleteObject(alt_br);
    DeleteObject(cell_br);
    DeleteObject(pen);

    *py = y + tbl->rows * row_h + 8;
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
    int in_math = 0;
    wchar_t math_buf[2048];
    int math_buf_len = 0;
    int code_indent = 0;
    HBRUSH bg_br = CreateSolidBrush(th->card_bg);

    cs_hit_clear(hits);
    FillRect(hdc, area, bg_br);
    DeleteObject(bg_br);

    if (th->grid_step > 0 && th->grid_line != 0) {
        HPEN gp = CreatePen(PS_SOLID, 1, th->grid_line);
        HGDIOBJ op = SelectObject(hdc, gp);
        int gx, gy;
        int off_y = scroll_y % th->grid_step;
        for (gy = area->top - off_y; gy < area->bottom; gy += th->grid_step) {
            if (gy >= area->top) {
                MoveToEx(hdc, area->left, gy, NULL);
                LineTo(hdc, area->right, gy);
            }
        }
        if (rc->theme_id == CS_THEME_SORA) {
            for (gx = area->left; gx < area->right; gx += th->grid_step) {
                MoveToEx(hdc, gx, area->top, NULL);
                LineTo(hdc, gx, area->bottom);
            }
        }
        SelectObject(hdc, op);
        DeleteObject(gp);
    }
    SetBkMode(hdc, TRANSPARENT);

    while (*s) {
        const wchar_t *eol = s;
        int indent = 0;
        const wchar_t *t;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;

        if (line_no == 0) {
            const wchar_t *ts = s;
            RECT tr = { area->left + pad, y, max_x, y + 36 };
            wchar_t dbuf[32] = L"";
            while (ts < eol && *ts == L'#') ts++;
            if (ts > s && ts < eol && (*ts == L' ' || *ts == L'\t')) {
                while (ts < eol && (*ts == L' ' || *ts == L'\t')) ts++;
            } else {
                ts = s;
            }
            if (st && eol > ts) {
                wchar_t tkey[CS_MAX_TITLE];
                size_t tlen = (size_t)(eol - ts);
                int pidx;
                if (tlen >= CS_MAX_TITLE) tlen = CS_MAX_TITLE - 1;
                memcpy(tkey, ts, tlen * sizeof(wchar_t));
                tkey[tlen] = L'\0';
                while (tlen > 0 && (tkey[tlen - 1] == L' ' || tkey[tlen - 1] == L'\t'))
                    tkey[--tlen] = L'\0';
                pidx = cs_store_find(st, tkey);
                if (pidx >= 0 && pidx < st->count) {
                    int64_t uts = st->pages[pidx].updated ? st->pages[pidx].updated : st->pages[pidx].created;
                    if (uts > 0) {
                        time_t tt = (time_t)uts;
                        struct tm *tmv = localtime(&tt);
                        if (tmv) {
                            _snwprintf(dbuf, 31, L"%ls %04d-%02d-%02d %02d:%02d",
                                       RTR(rc, L"\u66F4\u65B0:", L"Updated:"),
                                       tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday,
                                       tmv->tm_hour, tmv->tm_min);
                            dbuf[31] = L'\0';
                        }
                    }
                }
            }
            if (dbuf[0] && tr.right - tr.left > 210)
                tr.right -= 146;
            SelectObject(hdc, rc->f_title);
            SetTextColor(hdc, th->text);
            if (tr.bottom >= area->top && tr.top <= area->bottom) {
                DrawTextW(hdc, ts, (int)(eol - ts), &tr, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
                if (dbuf[0]) {
                    RECT dr = { tr.right + 6, y + 10, max_x, y + 28 };
                    SelectObject(hdc, rc->f_small);
                    SetTextColor(hdc, th->text_dim);
                    DrawTextW(hdc, dbuf, -1, &dr, DT_RIGHT | DT_BOTTOM | DT_SINGLELINE);
                }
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
            if (!in_fence && !in_code && (size_t)(eol - t) >= 2 && t[0] == L'$' && t[1] == L'$') {
                /* Single-line display math $$ ... $$ or multi-line $$ block toggle */
                const wchar_t *after = t + 2;
                const wchar_t *te = eol;
                while (te > after && iswspace(te[-1])) te--;
                if (!in_math && te >= after + 2 && te[-1] == L'$' && te[-2] == L'$') {
                    const wchar_t *ms = after;
                    const wchar_t *me = te - 2;
                    while (ms < me && iswspace(*ms)) ms++;
                    while (me > ms && iswspace(me[-1])) me--;
                    if (me > ms) {
                        MathBox mb = math_measure(hdc, ms, (int)(me - ms), 20, 1);
                        int box_h = mb.ascent + mb.descent + 16;
                        RECT mr = { area->left + pad, y + 3, max_x, y + 3 + box_h };
                        if (mr.bottom >= area->top && mr.top <= area->bottom) {
                            COLORREF mbg = blend_rgb(th->card_bg, th->code_bg, 65, 100);
                            HBRUSH mbr = CreateSolidBrush(mbg);
                            HPEN mpn = CreatePen(PS_SOLID, 1, th->border);
                            HGDIOBJ ob = SelectObject(hdc, mbr);
                            HGDIOBJ op = SelectObject(hdc, mpn);
                            int mx = mr.left + ((mr.right - mr.left) - mb.width) / 2;
                            if (mx < mr.left + 10) mx = mr.left + 10;
                            RoundRect(hdc, mr.left, mr.top, mr.right, mr.bottom, 6, 6);
                            SelectObject(hdc, ob);
                            SelectObject(hdc, op);
                            DeleteObject(mbr);
                            DeleteObject(mpn);
                            math_draw(hdc, ms, (int)(me - ms), mx, mr.top + 8 + mb.ascent, 20, 1, th->text);
                        }
                        y += box_h + 8;
                    }
                } else if (!in_math) {
                    in_math = 1;
                    math_buf_len = 0;
                    math_buf[0] = L'\0';
                } else {
                    in_math = 0;
                    if (math_buf_len > 0) {
                        MathBox mb = math_measure(hdc, math_buf, math_buf_len, 20, 1);
                        int box_h = mb.ascent + mb.descent + 16;
                        RECT mr = { area->left + pad, y + 3, max_x, y + 3 + box_h };
                        if (mr.bottom >= area->top && mr.top <= area->bottom) {
                            COLORREF mbg = blend_rgb(th->card_bg, th->code_bg, 65, 100);
                            HBRUSH mbr = CreateSolidBrush(mbg);
                            HPEN mpn = CreatePen(PS_SOLID, 1, th->border);
                            HGDIOBJ ob = SelectObject(hdc, mbr);
                            HGDIOBJ op = SelectObject(hdc, mpn);
                            int mx = mr.left + ((mr.right - mr.left) - mb.width) / 2;
                            if (mx < mr.left + 10) mx = mr.left + 10;
                            RoundRect(hdc, mr.left, mr.top, mr.right, mr.bottom, 6, 6);
                            SelectObject(hdc, ob);
                            SelectObject(hdc, op);
                            DeleteObject(mbr);
                            DeleteObject(mpn);
                            math_draw(hdc, math_buf, math_buf_len, mx, mr.top + 8 + mb.ascent, 20, 1, th->text);
                        }
                        y += box_h + 8;
                    }
                    math_buf_len = 0;
                }
            } else if (in_math) {
                int add = (int)(eol - t);
                if (math_buf_len > 0 && math_buf_len < 2046) math_buf[math_buf_len++] = L' ';
                if (add > 2047 - math_buf_len) add = 2047 - math_buf_len;
                if (add > 0) {
                    memcpy(math_buf + math_buf_len, t, (size_t)add * sizeof(wchar_t));
                    math_buf_len += add;
                    math_buf[math_buf_len] = L'\0';
                }
            } else if ((size_t)(eol - t) >= 3 && t[0] == L'`' && t[1] == L'`' && t[2] == L'`') {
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

            if (!in_code && (size_t)(eol - t) >= 6 && _wcsnicmp(t, L"table:", 6) == 0) {
                /* Cosense table:Title (indented tab-separated rows) */
                PreviewTable *tbl = (PreviewTable *)calloc(1, sizeof(PreviewTable));
                int t_indent = indent;
                int x0 = area->left + pad + indent * 16;
                if (y + 20 >= area->top && y <= area->bottom) {
                    SelectObject(hdc, rc->f_small);
                    SetTextColor(hdc, th->text_dim);
                    TextOutW(hdc, x0, y + 2, t, (int)(eol - t));
                }
                y += 20;
                if (tbl) {
                    tbl->has_header = 1;
                    while (*eol) {
                        const wchar_t *ns = (*eol == L'\r' && eol[1] == L'\n') ? (eol + 2) : (eol + 1);
                        const wchar_t *ne = ns, *nt = ns;
                        int ni = 0;
                        while (*ne && *ne != L'\r' && *ne != L'\n') ne++;
                        while (nt < ne && (*nt == L' ' || *nt == L'\t')) { ni++; nt++; }
                        if (nt == ne || ni <= t_indent) break;
                        if (tbl->rows < PTBL_MAX_ROWS) {
                            const wchar_t *p = nt;
                            int col = 0;
                            while (p <= ne && col < PTBL_MAX_COLS) {
                                const wchar_t *tab = p;
                                size_t clen;
                                while (tab < ne && *tab != L'\t') tab++;
                                clen = (size_t)(tab - p);
                                if (clen >= PTBL_CELL_CAP) clen = PTBL_CELL_CAP - 1;
                                if (clen > 0) memcpy(tbl->cells[tbl->rows][col], p, clen * sizeof(wchar_t));
                                tbl->cells[tbl->rows][col][clen] = L'\0';
                                col++;
                                if (tab >= ne) break;
                                p = tab + 1;
                            }
                            if (col > tbl->cols) tbl->cols = col;
                            tbl->rows++;
                        }
                        eol = ne;
                        line_no++;
                    }
                    if (tbl->rows > 0 && tbl->cols > 0)
                        draw_preview_table(hdc, rc, tbl, x0, max_x, &y, area);
                    free(tbl);
                }
            } else if (!in_code && t < eol && wcschr(t, L'|') != NULL && wcschr(t, L'|') < eol) {
                /* Check if next line is a Markdown table separator | --- | --- | */
                const wchar_t *ns = (*eol == L'\r' && eol[1] == L'\n') ? (eol + 2) : (*eol ? (eol + 1) : NULL);
                const wchar_t *ne = ns, *nt = ns;
                int tmp_align[PTBL_MAX_COLS] = { 0 };
                int is_tbl = 0;
                if (ns) {
                    while (*ne && *ne != L'\r' && *ne != L'\n') ne++;
                    while (nt < ne && (*nt == L' ' || *nt == L'\t')) nt++;
                    is_tbl = is_md_table_sep_line(nt, ne, tmp_align, PTBL_MAX_COLS);
                }
                if (is_tbl) {
                    PreviewTable *tbl = (PreviewTable *)calloc(1, sizeof(PreviewTable));
                    if (tbl) {
                        int c;
                        tbl->has_header = 1;
                        tbl->cols = parse_md_table_row(t, eol, tbl->cells[0]);
                        tbl->rows = 1;
                        for (c = 0; c < PTBL_MAX_COLS; c++) tbl->align[c] = tmp_align[c];
                        eol = ne;
                        line_no++;
                        while (*eol) {
                            const wchar_t *rs = (*eol == L'\r' && eol[1] == L'\n') ? (eol + 2) : (eol + 1);
                            const wchar_t *re = rs, *rt = rs;
                            const wchar_t *pipe;
                            while (*re && *re != L'\r' && *re != L'\n') re++;
                            while (rt < re && (*rt == L' ' || *rt == L'\t')) rt++;
                            pipe = wcschr(rt, L'|');
                            if (rt == re || !pipe || pipe >= re) break;
                            if (tbl->rows < PTBL_MAX_ROWS) {
                                int rc_cols = parse_md_table_row(rt, re, tbl->cells[tbl->rows]);
                                if (rc_cols > tbl->cols) tbl->cols = rc_cols;
                                tbl->rows++;
                            }
                            eol = re;
                            line_no++;
                        }
                        draw_preview_table(hdc, rc, tbl, area->left + pad, max_x, &y, area);
                        free(tbl);
                    }
                } else {
                    int x0 = area->left + pad + indent * 18;
                    if (indent > 0 && y + 20 >= area->top && y <= area->bottom) {
                        SelectObject(hdc, rc->f_body);
                        SetTextColor(hdc, th->text_dim);
                        TextOutW(hdc, x0 - 12, y, L"\u2022", 1);
                    }
                    draw_inline_runs(hdc, rc, st, t, eol, x0, max_x, &y, area, hits);
                }
            } else if (!in_code && (size_t)(eol - t) >= 5 && _wcsnicmp(t, L"code:", 5) == 0) {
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

    {
        int content_h = (y + scroll_y - area->top) + pad;
        int view_h = area->bottom - area->top;
        if (content_h > view_h && view_h > 24) {
            int track_x0 = area->right - 10;
            int track_x1 = area->right - 2;
            int track_y0 = area->top + 4;
            int track_y1 = area->bottom - 4;
            int track_h  = track_y1 - track_y0;
            int thumb_h  = (int)((double)view_h * (double)track_h / (double)content_h);
            int max_s    = content_h - view_h;
            int thumb_y;
            HBRUSH br_tr, br_th;
            HPEN pn_null;
            HGDIOBJ old_b, old_p;

            if (thumb_h < 28) thumb_h = 28;
            if (thumb_h > track_h) thumb_h = track_h;
            thumb_y = track_y0 + (max_s > 0 ? (int)((double)scroll_y * (double)(track_h - thumb_h) / (double)max_s) : 0);

            pn_null = (HPEN)GetStockObject(NULL_PEN);
            br_tr = CreateSolidBrush(th->panel_bg);
            br_th = CreateSolidBrush(th->border);
            old_p = SelectObject(hdc, pn_null);
            old_b = SelectObject(hdc, br_tr);
            RoundRect(hdc, track_x0, track_y0, track_x1 + 1, track_y1 + 1, 6, 6);
            SelectObject(hdc, br_th);
            RoundRect(hdc, track_x0 + 1, thumb_y, track_x1, thumb_y + thumb_h + 1, 6, 6);
            SelectObject(hdc, old_b);
            SelectObject(hdc, old_p);
            DeleteObject(br_tr);
            DeleteObject(br_th);
        }
        return content_h;
    }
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

    if (th->grid_step > 0 && th->grid_line != 0) {
        HPEN gp = CreatePen(PS_SOLID, 1, th->grid_line);
        HGDIOBJ op = SelectObject(hdc, gp);
        int gx, gy;
        int off_y = scroll_y % th->grid_step;
        for (gy = area->top - off_y; gy < area->bottom; gy += th->grid_step) {
            if (gy >= area->top) {
                MoveToEx(hdc, area->left, gy, NULL);
                LineTo(hdc, area->right, gy);
            }
        }
        if (rc->theme_id == CS_THEME_SORA) {
            for (gx = area->left; gx < area->right; gx += th->grid_step) {
                MoveToEx(hdc, gx, area->top, NULL);
                LineTo(hdc, gx, area->bottom);
            }
        }
        SelectObject(hdc, op);
        DeleteObject(gp);
    }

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
        DrawTextW(hdc, L"\u95A2\u9023\u30DA\u30FC\u30B8\uFF081-hop / 2-hop \u30EA\u30F3\u30AF\uFF09\u306F\u307E\u3060\u3042\u308A\u307E\u305B\u3093\u3002[[\u30EA\u30F3\u30AF]] / [\u30EA\u30F3\u30AF] / #\u30BF\u30B0 \u3067\u7E4B\u304C\u308A\u307E\u3059\u3002",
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
                draw_card_box(hdc, rc, &cr, (hover_hit == hit_idx), p->pinned);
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

void cs_render_page_attachments(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const wchar_t *doc_name,
    const RECT *area,
    CsHitList *hits)
{
    const CsTheme *th = &rc->th;
    wchar_t names[24][MAX_PATH];
    wchar_t paths[24][MAX_PATH * 2];
    int cnt, i;
    int x = area->left + 10;
    int y = area->top + 4;
    int chip_h = (area->bottom - area->top) - 8;
    HBRUSH bg_br = CreateSolidBrush(th->panel_bg);
    HBRUSH chip_br = CreateSolidBrush(th->card_bg);
    HPEN sep = CreatePen(PS_SOLID, 1, th->border);
    HGDIOBJ op, ob;

    cs_hit_clear(hits);
    FillRect(hdc, area, bg_br);
    DeleteObject(bg_br);

    op = SelectObject(hdc, sep);
    MoveToEx(hdc, area->left, area->top, NULL);
    LineTo(hdc, area->right, area->top);

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, rc->f_small);
    SetTextColor(hdc, th->text_dim);
    {
        RECT lr = { x, y, x + 52, y + chip_h };
        DrawTextW(hdc, RTR(rc, L"\u6DFB\u4ED8:", L"Files:"), -1, &lr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        x += 46;
    }

    cnt = cs_store_list_attachments(st, doc_name, names, paths, 24);
    ob = SelectObject(hdc, chip_br);
    for (i = 0; i < cnt && x < area->right - 30; i++) {
        wchar_t lbl[MAX_PATH + 8];
        SIZE sz = { 0, 0 };
        int cw;
        RECT cr;
        _snwprintf(lbl, MAX_PATH + 7, L"[%ls]", names[i]);
        lbl[MAX_PATH + 7] = L'\0';
        GetTextExtentPoint32W(hdc, lbl, (int)wcslen(lbl), &sz);
        cw = sz.cx + 14;
        if (cw > 220) cw = 220;
        if (x + cw > area->right - 8) break;
        SetRect(&cr, x, y, x + cw, y + chip_h);
        RoundRect(hdc, cr.left, cr.top, cr.right, cr.bottom, 6, 6);
        SetTextColor(hdc, th->link);
        {
            RECT tr = { cr.left + 7, cr.top, cr.right - 7, cr.bottom };
            DrawTextW(hdc, lbl, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        hit_add(hits, &cr, 2, i, paths[i]);
        x += cw + 6;
    }

    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(chip_br);
    DeleteObject(sep);
}

/* -------------------------------------------------------------------------
 * Monthly Calendar View (Full-screen grid with notes placed per day)
 * ------------------------------------------------------------------------- */
static int cal_is_leap(int y)
{
    return (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}

static int cal_days_in_month(int y, int m)
{
    static const int dm[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m < 1 || m > 12) return 30;
    if (m == 2 && cal_is_leap(y)) return 29;
    return dm[m - 1];
}

static int cal_first_weekday(int y, int m)
{
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_year = y - 1900;
    t.tm_mon  = m - 1;
    t.tm_mday = 1;
    t.tm_hour = 12;
    if (mktime(&t) == (time_t)-1) return 0;
    return t.tm_wday; /* 0=Sun .. 6=Sat */
}

static int parse_ymd_at(const wchar_t *s, int *oy, int *om, int *od)
{
    int y, m, d;
    if (!s) return 0;
    if (!iswdigit(s[0]) || !iswdigit(s[1]) || !iswdigit(s[2]) || !iswdigit(s[3])) return 0;
    if (s[4] != L'-' && s[4] != L'/') return 0;
    if (!iswdigit(s[5]) || !iswdigit(s[6])) return 0;
    if (s[7] != s[4]) return 0;
    if (!iswdigit(s[8]) || !iswdigit(s[9])) return 0;
    if (iswdigit(s[10])) return 0;
    y = (s[0] - L'0') * 1000 + (s[1] - L'0') * 100 + (s[2] - L'0') * 10 + (s[3] - L'0');
    m = (s[5] - L'0') * 10 + (s[6] - L'0');
    d = (s[8] - L'0') * 10 + (s[9] - L'0');
    if (y < 1970 || y > 2199 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    if (oy) *oy = y;
    if (om) *om = m;
    if (od) *od = d;
    return 1;
}

static int extract_title_ymd(const wchar_t *title, int *oy, int *om, int *od)
{
    const wchar_t *p;
    if (!title) return 0;
    for (p = title; *p; p++) {
        if (iswdigit(*p) && (p == title || !iswdigit(p[-1]))) {
            if (parse_ymd_at(p, oy, om, od)) return 1;
        }
    }
    return 0;
}

static int is_howm_kind_char(wchar_t c)
{
    return (c == L'@' || c == L'!' || c == L'+' || c == L'-' || c == L'~' || c == L'.');
}

/* Check if page belongs to (year, month, day) as a normal note:
 * 1) Explicit YYYY-MM-DD / YYYY/MM/DD in title
 * 2) Fallback to created (when sort_mode==CS_SORT_CREATED) or updated timestamp */
static int page_matches_cal_note_ymd(const CsPage *p, int sort_mode, int year, int month, int day)
{
    int ty = 0, tm_m = 0, td = 0;
    if (!p) return 0;
    if (extract_title_ymd(p->title, &ty, &tm_m, &td)) {
        return (ty == year && tm_m == month && td == day);
    }
    {
        int64_t ts = (sort_mode == CS_SORT_CREATED) ? p->created : p->updated;
        time_t tt = (time_t)ts;
        struct tm *tmv = localtime(&tt);
        if (tmv) {
            return (tmv->tm_year + 1900 == year &&
                    tmv->tm_mon + 1 == month &&
                    tmv->tm_mday == day);
        }
    }
    return 0;
}

static void cal_format_chip_title(const wchar_t *title, wchar_t *out, size_t cap)
{
    const wchar_t *s = title ? title : L"";
    int y, m, d;
    if (parse_ymd_at(s, &y, &m, &d)) {
        const wchar_t *rest = s + 10;
        while (*rest == L' ' || *rest == L'\t' || *rest == L'_' || *rest == L'-' || *rest == L':')
            rest++;
        if (*rest) s = rest;
    }
    wcsncpy(out, s, cap - 1);
    out[cap - 1] = L'\0';
}

int cs_calendar_collect_day_entries(
    const CsStore *st,
    const int *indices,
    int count,
    int sort_mode,
    int schedule_only,
    int year,
    int month,
    int day,
    CsCalEntry *out_entries,
    int max_out)
{
    int i, found = 0;
    if (!st || !indices || !out_entries || max_out <= 0) return 0;

    /* Pass 1: collect explicit howm schedule / deadline / TODO lines [YYYY-MM-DD](@|!|+|-|~|.) */
    for (i = 0; i < count && found < max_out; i++) {
        int pidx = indices[i];
        const CsPage *pg;
        const wchar_t *p;
        if (pidx < 0 || pidx >= st->count) continue;
        pg = &st->pages[pidx];
        p = pg->body;
        if (!p || !pg->body_len) continue;
        while (*p && found < max_out) {
            const wchar_t *eol = p;
            const wchar_t *q;
            while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
            for (q = p; q + 13 <= eol && found < max_out; q++) {
                int y = 0, m = 0, d = 0;
                if (*q == L'[' && parse_ymd_at(q + 1, &y, &m, &d) &&
                    q[11] == L']' && is_howm_kind_char(q[12])) {
                    if (y == year && m == month && d == day) {
                        CsCalEntry *e = &out_entries[found++];
                        const wchar_t *ts = q + 13;
                        size_t slen;
                        while (ts < eol && (*ts == L' ' || *ts == L'\t')) ts++;
                        e->is_event    = 1;
                        e->page_idx    = pidx;
                        e->kind        = q[12];
                        e->char_offset = (size_t)(q - pg->body);
                        slen = (size_t)(eol - ts);
                        if (slen > 0) {
                            if (slen >= CS_MAX_TITLE) slen = CS_MAX_TITLE - 1;
                            memcpy(e->label, ts, slen * sizeof(wchar_t));
                            e->label[slen] = L'\0';
                        } else {
                            cal_format_chip_title(pg->title, e->label, CS_MAX_TITLE);
                        }
                    }
                    break;
                }
            }
            p = eol;
            if (*p == L'\r') p++;
            if (*p == L'\n') p++;
        }
    }

    if (schedule_only) return found;

    /* Pass 2: collect normal notes matching this date (skip pages already listed as event on this date) */
    for (i = 0; i < count && found < max_out; i++) {
        int pidx = indices[i];
        int j, already = 0;
        if (pidx < 0 || pidx >= st->count) continue;
        for (j = 0; j < found; j++) {
            if (out_entries[j].page_idx == pidx) { already = 1; break; }
        }
        if (already) continue;
        if (page_matches_cal_note_ymd(&st->pages[pidx], sort_mode, year, month, day)) {
            CsCalEntry *e = &out_entries[found++];
            e->is_event    = 0;
            e->page_idx    = pidx;
            e->kind        = 0;
            e->char_offset = 0;
            cal_format_chip_title(st->pages[pidx].title, e->label, CS_MAX_TITLE);
        }
    }
    return found;
}

int cs_render_month_calendar(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const int *indices,
    int count,
    const RECT *area,
    int year,
    int month,
    int hover_page,
    int sort_mode,
    int schedule_only,
    CsHitList *hits)
{
    const CsTheme *th = &rc->th;
    int aw = area->right - area->left;
    int ah = area->bottom - area->top;
    int hdr_h = 40;
    int dow_h = 24;
    int first_wday, dim, prev_y, prev_m, prev_dim, next_y, next_m;
    int total_cells, rows, r, c;
    int grid_top, grid_h;
    SYSTEMTIME now_st;
    HBRUSH bg_br, hdr_br, cell_br, out_br, today_br, chip_br, chip_hov_br, plus_br;
    HPEN grid_pen, today_pen, chip_pen, chip_hov_pen;
    HGDIOBJ ob, op, of;
    static const wchar_t *dow_lbl_ja[7] = {
        L"\u65E5", L"\u6708", L"\u706B", L"\u6C34", L"\u6728", L"\u91D1", L"\u571F"
    };
    static const wchar_t *dow_lbl_en[7] = {
        L"Sun", L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat"
    };
    static const wchar_t *mon_en[12] = {
        L"Jan", L"Feb", L"Mar", L"Apr", L"May", L"Jun",
        L"Jul", L"Aug", L"Sep", L"Oct", L"Nov", L"Dec"
    };
    const wchar_t **dow_lbl = rc->ui_lang ? dow_lbl_en : dow_lbl_ja;
    COLORREF sun_col = th->is_dark ? RGB(240, 128, 128) : RGB(205, 62, 62);
    COLORREF sat_col = th->is_dark ? RGB(120, 178, 245) : RGB(45, 110, 200);
    COLORREF ev_sched_col = th->is_dark ? RGB(96, 165, 250) : RGB(37, 99, 235);
    COLORREF ev_dead_col  = th->is_dark ? RGB(248, 113, 113) : RGB(220, 38, 38);
    COLORREF ev_todo_col  = th->is_dark ? RGB(74, 222, 128) : RGB(22, 163, 74);
    COLORREF out_bg_col = blend_rgb(th->bg, th->panel_bg, 55, 100);
    COLORREF today_bg_col = blend_rgb(th->card_bg, th->link, th->is_dark ? 18 : 10, 100);

    cs_hit_clear(hits);
    if (aw <= 0 || ah <= 0) return ah;

    GetLocalTime(&now_st);
    if (year < 1970 || year > 2199) year = now_st.wYear;
    if (month < 1 || month > 12) month = now_st.wMonth;

    first_wday = cal_first_weekday(year, month);
    dim = cal_days_in_month(year, month);
    prev_y = (month == 1) ? (year - 1) : year;
    prev_m = (month == 1) ? 12 : (month - 1);
    prev_dim = cal_days_in_month(prev_y, prev_m);
    next_y = (month == 12) ? (year + 1) : year;
    next_m = (month == 12) ? 1 : (month + 1);

    total_cells = first_wday + dim;
    rows = (total_cells + 6) / 7;
    if (rows < 5) rows = 5;

    bg_br       = CreateSolidBrush(th->bg);
    hdr_br      = CreateSolidBrush(th->panel_bg);
    cell_br     = CreateSolidBrush(th->card_bg);
    out_br      = CreateSolidBrush(out_bg_col);
    today_br    = CreateSolidBrush(today_bg_col);
    chip_br     = CreateSolidBrush(th->panel_bg);
    chip_hov_br = CreateSolidBrush(th->card_hover);
    plus_br     = CreateSolidBrush(th->panel_bg);
    grid_pen     = CreatePen(PS_SOLID, 1, th->border);
    today_pen    = CreatePen(PS_SOLID, 2, th->link);
    chip_pen     = CreatePen(PS_SOLID, 1, th->card_border);
    chip_hov_pen = CreatePen(PS_SOLID, 1, th->link);

    FillRect(hdc, area, bg_br);
    SetBkMode(hdc, TRANSPARENT);

    /* Top calendar header bar */
    {
        RECT hr = { area->left, area->top, area->right, area->top + hdr_h };
        RECT b_prev  = { area->left + 12, area->top + 7, area->left + 78, area->top + 33 };
        RECT b_today = { area->left + 84, area->top + 7, area->left + 136, area->top + 33 };
        RECT b_next  = { area->left + 142, area->top + 7, area->left + 208, area->top + 33 };
        RECT b_mode  = { area->right - 116, area->top + 7, area->right - 12, area->top + 33 };
        RECT b_date  = { area->right - 216, area->top + 7, area->right - 122, area->top + 33 };
        RECT tr      = { area->left + 216, area->top, area->right - 224, area->top + hdr_h };
        wchar_t mtitle[64];

        FillRect(hdc, &hr, hdr_br);
        op = SelectObject(hdc, grid_pen);
        MoveToEx(hdc, area->left, hr.bottom - 1, NULL);
        LineTo(hdc, area->right, hr.bottom - 1);

        ob = SelectObject(hdc, cell_br);
        SelectObject(hdc, chip_pen);
        RoundRect(hdc, b_prev.left, b_prev.top, b_prev.right, b_prev.bottom, 6, 6);
        RoundRect(hdc, b_today.left, b_today.top, b_today.right, b_today.bottom, 6, 6);
        RoundRect(hdc, b_next.left, b_next.top, b_next.right, b_next.bottom, 6, 6);
        if (aw >= 520)
            RoundRect(hdc, b_date.left, b_date.top, b_date.right, b_date.bottom, 6, 6);

        of = SelectObject(hdc, rc->f_small);
        SetTextColor(hdc, th->text);
        DrawTextW(hdc, RTR(rc, L"\u25C0 \u524D\u6708", L"\u25C0 Prev"), -1, &b_prev, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DrawTextW(hdc, RTR(rc, L"\u4ECA\u65E5", L"Today"), -1, &b_today, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DrawTextW(hdc, RTR(rc, L"\u7FCC\u6708 \u25B6", L"Next \u25B6"), -1, &b_next, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (aw >= 520)
            DrawTextW(hdc, RTR(rc, L"\u65E5\u4ED8\u518D\u5272\u5F53", L"Auto-Date"), -1, &b_date, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        /* Schedule-only / All toggle button on right */
        {
            HBRUSH mb = CreateSolidBrush(schedule_only ? th->link : th->card_bg);
            HPEN mp = CreatePen(PS_SOLID, 1, schedule_only ? th->link : th->card_border);
            SelectObject(hdc, mb);
            SelectObject(hdc, mp);
            RoundRect(hdc, b_mode.left, b_mode.top, b_mode.right, b_mode.bottom, 6, 6);
            SetTextColor(hdc, schedule_only ? RGB(255, 255, 255) : th->text);
            DrawTextW(hdc, schedule_only ? RTR(rc, L"\u4E88\u5B9A\u306E\u307F\u8868\u793A", L"Schedule Only")
                                         : RTR(rc, L"\u3059\u3079\u3066\u8868\u793A", L"Show All"),
                      -1, &b_mode, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(hdc, cell_br);
            SelectObject(hdc, chip_pen);
            DeleteObject(mb);
            DeleteObject(mp);
        }

        hit_add(hits, &b_prev,  10, -1, L"");
        hit_add(hits, &b_today, 10,  0, L"");
        hit_add(hits, &b_next,  10,  1, L"");
        hit_add(hits, &b_mode,  10,  2, L"");
        if (aw >= 520)
            hit_add(hits, &b_date, 10, 3, L"");

        if (rc->ui_lang)
            _snwprintf(mtitle, 63, L"%ls %d", mon_en[(month >= 1 && month <= 12) ? (month - 1) : 0], year);
        else
            _snwprintf(mtitle, 63, L"%d\u5E74 %d\u6708", year, month);
        mtitle[63] = L'\0';
        SelectObject(hdc, rc->f_h1);
        SetTextColor(hdc, th->text);
        if (tr.right > tr.left + 80) {
            DrawTextW(hdc, mtitle, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else {
            RECT tr2 = { b_next.right + 12, area->top, b_mode.left - 8, area->top + hdr_h };
            DrawTextW(hdc, mtitle, -1, &tr2, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }

        SelectObject(hdc, of);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
    }

    /* Day-of-week header row */
    {
        RECT dr = { area->left, area->top + hdr_h, area->right, area->top + hdr_h + dow_h };
        FillRect(hdc, &dr, hdr_br);
        op = SelectObject(hdc, grid_pen);
        MoveToEx(hdc, area->left, dr.bottom - 1, NULL);
        LineTo(hdc, area->right, dr.bottom - 1);
        SelectObject(hdc, op);

        of = SelectObject(hdc, rc->f_bold);
        for (c = 0; c < 7; c++) {
            int x0 = area->left + (aw * c) / 7;
            int x1 = area->left + (aw * (c + 1)) / 7;
            RECT cr = { x0, dr.top, x1, dr.bottom };
            SetTextColor(hdc, (c == 0) ? sun_col : (c == 6) ? sat_col : th->text_dim);
            DrawTextW(hdc, dow_lbl[c], -1, &cr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        SelectObject(hdc, of);
    }

    /* Calendar day grid */
    grid_top = area->top + hdr_h + dow_h;
    grid_h = area->bottom - grid_top;
    if (grid_h < rows * 48) grid_h = rows * 48;

    for (r = 0; r < rows; r++) {
        int y0 = grid_top + (grid_h * r) / rows;
        int y1 = grid_top + (grid_h * (r + 1)) / rows;
        for (c = 0; c < 7; c++) {
            int x0 = area->left + (aw * c) / 7;
            int x1 = area->left + (aw * (c + 1)) / 7;
            int idx = r * 7 + c;
            int cy, cm, cd, in_cur = 1, is_today = 0;
            int ymd;
            RECT cell = { x0, y0, x1, y1 };
            RECT plus_rc = { x1 - 22, y0 + 3, x1 - 4, y0 + 20 };
            CsCalEntry entries[64];
            int day_cnt = 0;
            int chip_y, chip_h = 20, chip_gap = 2, i;

            if (idx < first_wday) {
                cy = prev_y; cm = prev_m; cd = prev_dim - first_wday + idx + 1;
                in_cur = 0;
            } else if (idx < first_wday + dim) {
                cy = year; cm = month; cd = idx - first_wday + 1;
                in_cur = 1;
            } else {
                cy = next_y; cm = next_m; cd = idx - first_wday - dim + 1;
                in_cur = 0;
            }
            is_today = (cy == now_st.wYear && cm == now_st.wMonth && cd == now_st.wDay);
            ymd = cy * 10000 + cm * 100 + cd;

            /* Cell background & border */
            FillRect(hdc, &cell, is_today ? today_br : (in_cur ? cell_br : out_br));
            op = SelectObject(hdc, grid_pen);
            MoveToEx(hdc, x1 - 1, y0, NULL); LineTo(hdc, x1 - 1, y1);
            MoveToEx(hdc, x0, y1 - 1, NULL); LineTo(hdc, x1, y1 - 1);
            SelectObject(hdc, op);

            if (is_today) {
                HGDIOBJ nb = SelectObject(hdc, GetStockObject(NULL_BRUSH));
                op = SelectObject(hdc, today_pen);
                Rectangle(hdc, x0 + 1, y0 + 1, x1 - 1, y1 - 1);
                SelectObject(hdc, op);
                SelectObject(hdc, nb);
            }

            /* Day number */
            {
                wchar_t dbuf[16];
                if (!in_cur && cd == 1)
                    _snwprintf(dbuf, 15, L"%d/%d", cm, cd);
                else
                    _snwprintf(dbuf, 15, L"%d", cd);
                dbuf[15] = L'\0';

                if (is_today) {
                    RECT badge = { x0 + 5, y0 + 3, x0 + 29, y0 + 21 };
                    HBRUSH tb = CreateSolidBrush(th->link);
                    HPEN tp = CreatePen(PS_SOLID, 1, th->link);
                    ob = SelectObject(hdc, tb);
                    op = SelectObject(hdc, tp);
                    RoundRect(hdc, badge.left, badge.top, badge.right, badge.bottom, 8, 8);
                    SelectObject(hdc, ob);
                    SelectObject(hdc, op);
                    DeleteObject(tb);
                    DeleteObject(tp);
                    of = SelectObject(hdc, rc->f_bold);
                    SetTextColor(hdc, RGB(255, 255, 255));
                    DrawTextW(hdc, dbuf, -1, &badge, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    SelectObject(hdc, of);
                } else {
                    RECT nr = { x0 + 6, y0 + 3, x1 - 24, y0 + 21 };
                    COLORREF ncol = !in_cur ? th->text_dim
                                  : (c == 0) ? sun_col
                                  : (c == 6) ? sat_col
                                             : th->text;
                    of = SelectObject(hdc, in_cur ? rc->f_bold : rc->f_small);
                    SetTextColor(hdc, ncol);
                    DrawTextW(hdc, dbuf, -1, &nr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    SelectObject(hdc, of);
                }
            }

            /* Small "+" button on top-right of each cell */
            if (x1 - x0 >= 64) {
                ob = SelectObject(hdc, plus_br);
                op = SelectObject(hdc, chip_pen);
                RoundRect(hdc, plus_rc.left, plus_rc.top, plus_rc.right, plus_rc.bottom, 4, 4);
                SelectObject(hdc, ob);
                SelectObject(hdc, op);
                of = SelectObject(hdc, rc->f_small);
                SetTextColor(hdc, th->text_dim);
                DrawTextW(hdc, L"+", -1, &plus_rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(hdc, of);
                hit_add(hits, &plus_rc, 11, ymd, L"");
            }

            /* Schedules & notes placed on this date */
            day_cnt = cs_calendar_collect_day_entries(st, indices, count, sort_mode, schedule_only,
                                                      cy, cm, cd, entries, 64);
            chip_y = y0 + 24;
            for (i = 0; i < day_cnt; i++) {
                int remaining = day_cnt - i;
                int avail_h = (y1 - 4) - chip_y;
                if (avail_h < chip_h) break;
                if (remaining > 1 && avail_h < chip_h * 2 + chip_gap) {
                    RECT mr = { x0 + 5, chip_y, x1 - 5, chip_y + 18 };
                    wchar_t mbuf[32];
                    if (rc->ui_lang)
                        _snwprintf(mbuf, 31, L"+%d more...", remaining);
                    else
                        _snwprintf(mbuf, 31, L"+%d\u4EF6...", remaining);
                    mbuf[31] = L'\0';
                    of = SelectObject(hdc, rc->f_small);
                    SetTextColor(hdc, th->link);
                    DrawTextW(hdc, mbuf, -1, &mr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    SelectObject(hdc, of);
                    hit_add(hits, &mr, 13, ymd, L"");
                    break;
                }
                {
                    const CsCalEntry *en = &entries[i];
                    int pidx = en->page_idx;
                    const CsPage *pg = &st->pages[pidx];
                    int hov = (pidx == hover_page);
                    RECT cr = { x0 + 4, chip_y, x1 - 5, chip_y + chip_h };

                    if (en->is_event) {
                        COLORREF bar_col = (en->kind == L'!') ? ev_dead_col
                                         : (en->kind == L'@') ? ev_sched_col
                                         : (en->kind == L'.') ? th->text_dim
                                                              : ev_todo_col;
                        COLORREF bg_ev = blend_rgb(th->card_bg, bar_col,
                                                   (en->kind == L'.') ? 6 : (th->is_dark ? 22 : 13), 100);
                        HBRUSH eb = CreateSolidBrush(hov ? th->card_hover : bg_ev);
                        HPEN ep = CreatePen(PS_SOLID, 1, hov ? th->link : bar_col);
                        HBRUSH bb = CreateSolidBrush(bar_col);
                        RECT bar = { cr.left + 1, cr.top + 1, cr.left + 4, cr.bottom - 1 };
                        RECT tr = { cr.left + 7, cr.top, cr.right - 4, cr.bottom };
                        wchar_t disp[CS_MAX_TITLE + 8];
                        wchar_t meta[64];
                        const wchar_t *pfx = (en->kind == L'@') ? L"\u25CF "
                                           : (en->kind == L'!') ? L"! "
                                           : (en->kind == L'.') ? L"\u2611 "
                                                                : L"\u2610 ";

                        ob = SelectObject(hdc, eb);
                        op = SelectObject(hdc, ep);
                        RoundRect(hdc, cr.left, cr.top, cr.right, cr.bottom, 5, 5);
                        FillRect(hdc, &bar, bb);
                        SelectObject(hdc, ob);
                        SelectObject(hdc, op);
                        DeleteObject(eb);
                        DeleteObject(ep);
                        DeleteObject(bb);

                        _snwprintf(disp, CS_MAX_TITLE + 7, L"%ls%ls", pfx, en->label);
                        disp[CS_MAX_TITLE + 7] = L'\0';
                        of = SelectObject(hdc, (en->kind == L'.' && rc->f_strike) ? rc->f_strike : rc->f_small);
                        SetTextColor(hdc, (en->kind == L'.') ? th->text_dim : (hov ? th->link : th->text));
                        DrawTextW(hdc, disp, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                        SelectObject(hdc, of);

                        _snwprintf(meta, 63, L"%llu:%lc", (unsigned long long)en->char_offset, en->kind);
                        meta[63] = L'\0';
                        hit_add(hits, &cr, 14, pidx, meta);
                    } else {
                        RECT tr = { cr.left + (pg->pinned ? 7 : 5), cr.top, cr.right - 4, cr.bottom };

                        ob = SelectObject(hdc, hov ? chip_hov_br : chip_br);
                        op = SelectObject(hdc, hov ? chip_hov_pen : chip_pen);
                        RoundRect(hdc, cr.left, cr.top, cr.right, cr.bottom, 5, 5);
                        SelectObject(hdc, ob);
                        SelectObject(hdc, op);

                        if (pg->pinned) {
                            RECT pb = { cr.left + 1, cr.top + 2, cr.left + 4, cr.bottom - 2 };
                            HBRUSH pbr = CreateSolidBrush(th->card_pin_bar);
                            FillRect(hdc, &pb, pbr);
                            DeleteObject(pbr);
                        }

                        of = SelectObject(hdc, rc->f_small);
                        SetTextColor(hdc, hov ? th->link : th->text);
                        DrawTextW(hdc, en->label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                        SelectObject(hdc, of);

                        hit_add(hits, &cr, 0, pidx, L"");
                    }
                }
                chip_y += chip_h + chip_gap;
            }

            /* Register day cell background last so chips & '+' button take priority */
            hit_add(hits, &cell, 12, ymd, L"");
        }
    }

    DeleteObject(bg_br);
    DeleteObject(hdr_br);
    DeleteObject(cell_br);
    DeleteObject(out_br);
    DeleteObject(today_br);
    DeleteObject(chip_br);
    DeleteObject(chip_hov_br);
    DeleteObject(plus_br);
    DeleteObject(grid_pen);
    DeleteObject(today_pen);
    DeleteObject(chip_pen);
    DeleteObject(chip_hov_pen);

    return ah;
}

/* -------------------------------------------------------------------------
 * Right Sidebar: Mini Monthly Calendar & Vertical 1-Hop / 2-Hop Link List
 * ------------------------------------------------------------------------- */
void cs_render_mini_calendar(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const int *indices,
    int count,
    const RECT *area,
    int year,
    int month,
    int sort_mode,
    CsHitList *hits)
{
    const CsTheme *th = &rc->th;
    int aw = area->right - area->left;
    int ah = area->bottom - area->top;
    int pad = 8;
    int hdr_h = 28;
    int dow_h = 18;
    int first_wday, dim, prev_y, prev_m, prev_dim, next_y, next_m;
    int rows = 6, r, c;
    int grid_top, grid_h, cw;
    SYSTEMTIME now_st;
    HBRUSH bg_br, cell_br, today_br;
    HPEN sep_pen, btn_pen;
    HGDIOBJ ob, op, of;
    static const wchar_t *dow_ja[7] = {
        L"\u65E5", L"\u6708", L"\u706B", L"\u6C34", L"\u6728", L"\u91D1", L"\u571F"
    };
    static const wchar_t *dow_en[7] = {
        L"S", L"M", L"T", L"W", L"T", L"F", L"S"
    };
    static const wchar_t *mon_en[12] = {
        L"Jan", L"Feb", L"Mar", L"Apr", L"May", L"Jun",
        L"Jul", L"Aug", L"Sep", L"Oct", L"Nov", L"Dec"
    };
    const wchar_t **dow_lbl = rc->ui_lang ? dow_en : dow_ja;
    COLORREF sun_col = th->is_dark ? RGB(240, 128, 128) : RGB(205, 62, 62);
    COLORREF sat_col = th->is_dark ? RGB(120, 178, 245) : RGB(45, 110, 200);
    COLORREF ev_col  = th->is_dark ? RGB(96, 165, 250) : RGB(37, 99, 235);
    COLORREF dead_col = th->is_dark ? RGB(248, 113, 113) : RGB(220, 38, 38);

    cs_hit_clear(hits);
    if (aw <= 0 || ah <= 0) return;

    GetLocalTime(&now_st);
    if (year < 1970 || year > 2199) year = now_st.wYear;
    if (month < 1 || month > 12) month = now_st.wMonth;

    first_wday = cal_first_weekday(year, month);
    dim = cal_days_in_month(year, month);
    prev_y = (month == 1) ? (year - 1) : year;
    prev_m = (month == 1) ? 12 : (month - 1);
    prev_dim = cal_days_in_month(prev_y, prev_m);
    next_y = (month == 12) ? (year + 1) : year;
    next_m = (month == 12) ? 1 : (month + 1);

    bg_br    = CreateSolidBrush(th->panel_bg);
    cell_br  = CreateSolidBrush(th->card_bg);
    today_br = CreateSolidBrush(th->link);
    sep_pen  = CreatePen(PS_SOLID, 1, th->border);
    btn_pen  = CreatePen(PS_SOLID, 1, th->card_border);

    FillRect(hdc, area, bg_br);
    SetBkMode(hdc, TRANSPARENT);

    /* Left & bottom divider */
    op = SelectObject(hdc, sep_pen);
    MoveToEx(hdc, area->left, area->top, NULL);
    LineTo(hdc, area->left, area->bottom);
    MoveToEx(hdc, area->left, area->bottom - 1, NULL);
    LineTo(hdc, area->right, area->bottom - 1);
    SelectObject(hdc, op);

    /* Header: <  YYYY-MM (click=Today)  > */
    {
        RECT b_prev = { area->left + pad, area->top + 4, area->left + pad + 24, area->top + 24 };
        RECT b_next = { area->right - pad - 24, area->top + 4, area->right - pad, area->top + 24 };
        RECT b_mid  = { b_prev.right + 4, area->top + 4, b_next.left - 4, area->top + 24 };
        wchar_t mtitle[48];

        ob = SelectObject(hdc, cell_br);
        op = SelectObject(hdc, btn_pen);
        RoundRect(hdc, b_prev.left, b_prev.top, b_prev.right, b_prev.bottom, 5, 5);
        RoundRect(hdc, b_next.left, b_next.top, b_next.right, b_next.bottom, 5, 5);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);

        of = SelectObject(hdc, rc->f_small);
        SetTextColor(hdc, th->text);
        DrawTextW(hdc, L"\u25C0", -1, &b_prev, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DrawTextW(hdc, L"\u25B6", -1, &b_next, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        if (rc->ui_lang)
            _snwprintf(mtitle, 47, L"%ls %d", mon_en[(month >= 1 && month <= 12) ? (month - 1) : 0], year);
        else
            _snwprintf(mtitle, 47, L"%d\u5E74 %d\u6708", year, month);
        mtitle[47] = L'\0';
        SelectObject(hdc, rc->f_bold);
        DrawTextW(hdc, mtitle, -1, &b_mid, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, of);

        hit_add(hits, &b_prev, 10, -1, L"");
        hit_add(hits, &b_mid,  10,  0, L"");
        hit_add(hits, &b_next, 10,  1, L"");
    }

    cw = aw - pad * 2;
    /* Day-of-week labels */
    of = SelectObject(hdc, rc->f_small);
    for (c = 0; c < 7; c++) {
        int x0 = area->left + pad + (cw * c) / 7;
        int x1 = area->left + pad + (cw * (c + 1)) / 7;
        RECT dr = { x0, area->top + hdr_h, x1, area->top + hdr_h + dow_h };
        SetTextColor(hdc, (c == 0) ? sun_col : (c == 6) ? sat_col : th->text_dim);
        DrawTextW(hdc, dow_lbl[c], -1, &dr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(hdc, of);

    /* 7x6 day cells */
    grid_top = area->top + hdr_h + dow_h + 2;
    grid_h = area->bottom - grid_top - 6;
    if (grid_h < rows * 20) grid_h = rows * 20;

    for (r = 0; r < rows; r++) {
        int y0 = grid_top + (grid_h * r) / rows;
        int y1 = grid_top + (grid_h * (r + 1)) / rows;
        for (c = 0; c < 7; c++) {
            int x0 = area->left + pad + (cw * c) / 7;
            int x1 = area->left + pad + (cw * (c + 1)) / 7;
            int idx = r * 7 + c;
            int cy, cm, cd, in_cur = 1, is_today = 0, ymd;
            RECT cell = { x0, y0, x1, y1 };
            CsCalEntry entries[8];
            int ecnt = 0, has_ev = 0, has_dead = 0, i;
            wchar_t dbuf[8];

            if (idx < first_wday) {
                cy = prev_y; cm = prev_m; cd = prev_dim - first_wday + idx + 1;
                in_cur = 0;
            } else if (idx < first_wday + dim) {
                cy = year; cm = month; cd = idx - first_wday + 1;
                in_cur = 1;
            } else {
                cy = next_y; cm = next_m; cd = idx - first_wday - dim + 1;
                in_cur = 0;
            }
            is_today = (cy == now_st.wYear && cm == now_st.wMonth && cd == now_st.wDay);
            ymd = cy * 10000 + cm * 100 + cd;

            ecnt = cs_calendar_collect_day_entries(st, indices, count, sort_mode, 0, cy, cm, cd, entries, 8);
            for (i = 0; i < ecnt; i++) {
                if (entries[i].is_event) {
                    has_ev = 1;
                    if (entries[i].kind == L'!') has_dead = 1;
                }
            }

            if (is_today) {
                RECT tr = { x0 + 3, y0 + 1, x1 - 3, y1 - 2 };
                HPEN tp = CreatePen(PS_SOLID, 1, th->link);
                ob = SelectObject(hdc, today_br);
                op = SelectObject(hdc, tp);
                RoundRect(hdc, tr.left, tr.top, tr.right, tr.bottom, 6, 6);
                SelectObject(hdc, ob);
                SelectObject(hdc, op);
                DeleteObject(tp);
            }

            _snwprintf(dbuf, 7, L"%d", cd);
            dbuf[7] = L'\0';
            of = SelectObject(hdc, (is_today || ecnt > 0) ? rc->f_bold : rc->f_small);
            SetTextColor(hdc, is_today ? RGB(255, 255, 255)
                            : !in_cur  ? th->text_dim
                            : (c == 0) ? sun_col
                            : (c == 6) ? sat_col
                                       : th->text);
            {
                RECT nr = { x0, y0, x1, y1 - 4 };
                DrawTextW(hdc, dbuf, -1, &nr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            SelectObject(hdc, of);

            /* Small dot indicator under date if notes/events exist */
            if (ecnt > 0) {
                int cx = (x0 + x1) / 2;
                int dy = y1 - 5;
                COLORREF dc = is_today ? RGB(255, 255, 255)
                            : has_dead ? dead_col
                            : has_ev   ? ev_col
                                       : th->card_pin_bar;
                HBRUSH db = CreateSolidBrush(dc);
                HPEN dp = CreatePen(PS_SOLID, 1, dc);
                ob = SelectObject(hdc, db);
                op = SelectObject(hdc, dp);
                Ellipse(hdc, cx - 2, dy - 2, cx + 3, dy + 3);
                SelectObject(hdc, ob);
                SelectObject(hdc, op);
                DeleteObject(db);
                DeleteObject(dp);
            }

            hit_add(hits, &cell, 12, ymd, L"");
        }
    }

    DeleteObject(bg_br);
    DeleteObject(cell_br);
    DeleteObject(today_br);
    DeleteObject(sep_pen);
    DeleteObject(btn_pen);
}

int cs_render_hops_vertical(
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
    int y = area->top + pad - scroll_y;
    int g, i;
    int item_h = 44;
    int gap = 6;
    HBRUSH bg_br = CreateSolidBrush(th->panel_bg);
    HPEN sep_pen = CreatePen(PS_SOLID, 1, th->border);
    HGDIOBJ op;

    cs_hit_clear(hits);
    FillRect(hdc, area, bg_br);
    DeleteObject(bg_br);

    /* Left divider */
    op = SelectObject(hdc, sep_pen);
    MoveToEx(hdc, area->left, area->top, NULL);
    LineTo(hdc, area->left, area->bottom);
    SelectObject(hdc, op);
    DeleteObject(sep_pen);

    SetBkMode(hdc, TRANSPARENT);

    if (!hops || hops->group_cnt == 0) {
        RECT er = { area->left + pad, area->top + 16, area->right - pad, area->top + 56 };
        SelectObject(hdc, rc->f_small);
        SetTextColor(hdc, th->text_dim);
        DrawTextW(hdc, RTR(rc, L"\u95A2\u9023\u30DA\u30FC\u30B8\u306F\u3042\u308A\u307E\u305B\u3093\n([[\u30EA\u30F3\u30AF]] / #\u30BF\u30B0\u3067\u7E4B\u304C\u308A\u307E\u3059)",
                               L"No related pages yet\n(Connect via [[Link]] or #tag)"),
                  -1, &er, DT_CENTER | DT_WORDBREAK);
        return 64;
    }

    for (g = 0; g < hops->group_cnt; g++) {
        const CsHopGroup *grp = &hops->groups[g];
        int is_hop1 = (grp->hub[0] == L'\0');
        RECT hr = { area->left + pad, y, area->right - pad, y + 22 };
        wchar_t hbuf[CS_MAX_TITLE + 16];

        if (is_hop1) {
            _snwprintf(hbuf, CS_MAX_TITLE + 15, L"%ls (%d)",
                       RTR(rc, L"1-hop \u30EA\u30F3\u30AF", L"1-hop Links"), grp->count);
        } else {
            _snwprintf(hbuf, CS_MAX_TITLE + 15, L"2-hop: %ls (%d)", grp->hub, grp->count);
        }
        hbuf[CS_MAX_TITLE + 15] = L'\0';

        if (hr.bottom >= area->top && hr.top <= area->bottom) {
            HBRUSH hb = CreateSolidBrush(is_hop1 ? th->hop1_badge_bg : th->hub_badge_bg);
            HPEN hp = CreatePen(PS_SOLID, 1, is_hop1 ? th->hop1_badge_bg : th->hub_badge_bg);
            HGDIOBJ ob = SelectObject(hdc, hb);
            HGDIOBJ op2 = SelectObject(hdc, hp);
            RECT tr = { hr.left + 8, hr.top, hr.right - 8, hr.bottom };
            RoundRect(hdc, hr.left, hr.top, hr.right, hr.bottom, 6, 6);
            SelectObject(hdc, ob);
            SelectObject(hdc, op2);
            DeleteObject(hb);
            DeleteObject(hp);
            SelectObject(hdc, rc->f_bold);
            SetTextColor(hdc, is_hop1 ? th->hop1_badge_fg : th->hub_badge_fg);
            DrawTextW(hdc, hbuf, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (!is_hop1)
                hit_add(hits, &hr, 1, -1, grp->hub);
        }
        y += 26;

        for (i = 0; i < grp->count; i++) {
            int pidx = grp->page_indices[i];
            const CsPage *pg;
            RECT cr = { area->left + pad, y, area->right - pad, y + item_h };
            if (pidx < 0 || pidx >= st->count) continue;
            pg = &st->pages[pidx];
            if (cr.bottom >= area->top && cr.top <= area->bottom) {
                int hit_idx = hits->count;
                int hov = (hit_idx == hover_hit);
                HBRUSH cb = CreateSolidBrush(hov ? th->card_hover : th->card_bg);
                HPEN cp = CreatePen(PS_SOLID, 1, hov ? th->link : th->card_border);
                HGDIOBJ ob = SelectObject(hdc, cb);
                HGDIOBJ op2 = SelectObject(hdc, cp);
                RECT tr = { cr.left + (pg->pinned ? 9 : 8), cr.top + 4, cr.right - 8, cr.top + 22 };
                RECT sr = { cr.left + (pg->pinned ? 9 : 8), cr.top + 23, cr.right - 8, cr.bottom - 4 };

                RoundRect(hdc, cr.left, cr.top, cr.right, cr.bottom, 6, 6);
                SelectObject(hdc, ob);
                SelectObject(hdc, op2);
                DeleteObject(cb);
                DeleteObject(cp);

                if (pg->pinned) {
                    RECT pb = { cr.left + 1, cr.top + 3, cr.left + 4, cr.bottom - 3 };
                    HBRUSH pbr = CreateSolidBrush(th->card_pin_bar);
                    FillRect(hdc, &pb, pbr);
                    DeleteObject(pbr);
                }

                SelectObject(hdc, rc->f_bold);
                SetTextColor(hdc, hov ? th->link : th->text);
                DrawTextW(hdc, pg->title, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                if (pg->snippet[0]) {
                    SelectObject(hdc, rc->f_small);
                    SetTextColor(hdc, th->text_dim);
                    DrawTextW(hdc, pg->snippet, -1, &sr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                }
                hit_add(hits, &cr, 0, pidx, pg->title);
            } else {
                hit_add(hits, &cr, 0, pidx, pg->title);
            }
            y += item_h + gap;
        }
        y += 6;
    }

    return (y + scroll_y - area->top) + pad;
}
