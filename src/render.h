#ifndef COSENSE_RENDER_H
#define COSENSE_RENDER_H

#include "store.h"

typedef struct CsHitItem {
    RECT    rc;
    int     kind;        /* 0=page_idx, 1=link_title, 2=url, 3=local_image_path */
    int     page_idx;
    wchar_t target[MAX_PATH * 2];
} CsHitItem;

typedef struct CsHitList {
    CsHitItem *items;
    int        count;
    int        cap;
} CsHitList;

enum CsThemeId {
    CS_THEME_LIGHT      = 0,
    CS_THEME_DARK       = 1,
    CS_THEME_KAMI_CREAM = 2,
    CS_THEME_KRAFT      = 3,
    CS_THEME_MATCHA     = 4,
    CS_THEME_SAKURA     = 5,
    CS_THEME_SORA       = 6,
    CS_THEME_CHOCO      = 7,
    CS_THEME_CLASSIC98  = 8,
    CS_THEME_COUNT      = 9
};

typedef struct CsTheme {
    int      is_dark;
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
    COLORREF pad_bg;
    COLORREF pad_text;
    COLORREF grid_line;     /* 0 = none, otherwise subtle desk grid / ruled line */
    int      grid_step;     /* pixel spacing for desk grid (e.g. 24), 0 = none */
} CsTheme;

typedef struct CsRenderCtx {
    int     theme_id;
    int     dark_mode;
    int     bevel_style;
    int     ui_lang;        /* 0=Japanese, 1=English */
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

void cs_render_init(CsRenderCtx *rc, int theme_id);
void cs_render_set_theme(CsRenderCtx *rc, int theme_id);
void cs_render_set_dark(CsRenderCtx *rc, int dark_mode);
const wchar_t *cs_theme_name(int theme_id);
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

/* Draw compact title list view (alternative to card grid); returns total content height */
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
    CsHitList *hits);

typedef struct CsCalEntry {
    int     is_event;        /* 1=howm schedule/TODO line, 0=normal note page */
    int     page_idx;
    wchar_t kind;            /* '@', '!', '+', '-', '~', '.', or 0 for normal note */
    size_t  char_offset;     /* offset of '[' in page->body when is_event==1 */
    wchar_t label[CS_MAX_TITLE];
} CsCalEntry;

/* Collect calendar entries (howm events + notes) belonging to a specific date (YYYY, MM, DD) */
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
    int max_out);

/* Draw full-screen monthly calendar view with notes & schedules placed on each day cell */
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

/* Draw vertical 1-hop & 2-hop link list for right sidebar; returns total content height */
int cs_render_hops_vertical(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const CsHopResult *hops,
    const RECT *area,
    int scroll_y,
    int hover_hit,
    CsHitList *hits);

/* Draw compact mini monthly calendar for right sidebar */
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

/* Draw slim bottom strip of non-image attachments in assets/<doc_name>/ */
void cs_render_page_attachments(
    HDC hdc,
    const CsRenderCtx *rc,
    const CsStore *st,
    const wchar_t *doc_name,
    const RECT *area,
    CsHitList *hits);

/* Free cached WIC image bitmaps (call on reload / exit) */
void cs_render_clear_img_cache(void);

#endif /* COSENSE_RENDER_H */
