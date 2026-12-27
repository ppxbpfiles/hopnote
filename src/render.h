#ifndef COSENSE_RENDER_H
#define COSENSE_RENDER_H

#include "store.h"

typedef struct CsHitItem {
    RECT    rc;
    int     kind;        /* 0=page_idx, 1=link_title, 2=url */
    int     page_idx;
    wchar_t target[CS_MAX_TITLE];
} CsHitItem;

typedef struct CsHitList {
    CsHitItem *items;
    int        count;
    int        cap;
} CsHitList;

typedef struct CsTheme {
    COLORREF bg;
    COLORREF panel_bg;
    COLORREF card_bg;
    COLORREF card_hover;
    COLORREF card_border;
    COLORREF card_pin_bar;
    COLORREF text;
    COLORREF text_dim;
    COLORREF link;
    COLORREF link_missing;
    COLORREF code_bg;
    COLORREF code_text;
    COLORREF quote_bar;
    COLORREF hub_badge_bg;
    COLORREF hub_badge_fg;
    COLORREF hop1_badge_bg;
    COLORREF hop1_badge_fg;
    COLORREF border;
} CsTheme;

typedef struct CsRenderCtx {
    int     dark_mode;
    CsTheme th;
    HFONT   f_title;
    HFONT   f_h1;
    HFONT   f_h2;
    HFONT   f_body;
    HFONT   f_bold;
    HFONT   f_italic;
    HFONT   f_strike;
    HFONT   f_under;
    HFONT   f_small;
    HFONT   f_code;
} CsRenderCtx;

void cs_render_init(CsRenderCtx *rc, int dark_mode);
void cs_render_set_dark(CsRenderCtx *rc, int dark_mode);
void cs_render_free(CsRenderCtx *rc);

void cs_hit_clear(CsHitList *hl);
void cs_hit_free(CsHitList *hl);
int  cs_hit_test(const CsHitList *hl, int x, int y);

/* Draw top-level Cosense card grid; returns total content height */
int cs_render_card_grid(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const int *indices,
    int count,
    const RECT *area,
    int scroll_y,
    int hover_idx,
    CsHitList *hits);

/* Draw Cosense-formatted page preview; returns total content height */
int cs_render_preview(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const wchar_t *text,
    const RECT *area,
    int scroll_y,
    CsHitList *hits);

/* Draw bottom 1-hop & 2-hop link cards; returns total content height */
int cs_render_hops(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const CsHopResult *hops,
    const RECT *area,
    int scroll_y,
    int hover_hit,
    CsHitList *hits);

/* Count local images referenced in page text */
int cs_count_page_images(const CsStore *st, const wchar_t *text);

/* Draw horizontal strip of images referenced in current page (for 1-pane WYSIWYG mode) */
void cs_render_page_images(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const wchar_t *text,
    const RECT *area,
    CsHitList *hits);

/* Free cached WIC image bitmaps (call on reload / exit) */
void cs_render_clear_img_cache(void);

#endif /* COSENSE_RENDER_H */
