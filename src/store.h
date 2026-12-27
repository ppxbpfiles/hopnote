#ifndef COSENSE_STORE_H
#define COSENSE_STORE_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>

#define CS_MAX_TITLE    256
#define CS_MAX_SNIPPET  240
#define CS_MAX_LINKS    256
#define CS_MAX_HOPS     128

typedef struct CsPage {
    wchar_t  title[CS_MAX_TITLE];
    wchar_t  filename[MAX_PATH];     /* Relative filename in notes/ (e.g. "PageTitle.txt") */
    wchar_t *body;                   /* Full UTF-16 text (line 1 = title, CRLF normalized) */
    size_t   body_len;
    wchar_t  snippet[CS_MAX_SNIPPET];
    wchar_t  thumb_rel[MAX_PATH];    /* First local image path e.g. "_assets/foo.png" if any */
    int64_t  created;                /* Unix timestamp (seconds) */
    int64_t  updated;                /* Unix timestamp (seconds) */
    int      pinned;                 /* 1=pinned to top of card grid */

    /* Extracted outgoing links ([Link] and #tag) */
    wchar_t **links;
    int       link_cnt;
    int       link_cap;
    int       backlink_cnt;          /* Cached count of incoming links */
} CsPage;

typedef struct CsHopGroup {
    wchar_t hub[CS_MAX_TITLE];       /* Empty "" for 1-hop Links; hub title for 2-hop */
    int    *page_indices;
    int     count;
    int     cap;
} CsHopGroup;

typedef struct CsHopResult {
    CsHopGroup *groups;
    int         group_cnt;
    int         group_cap;
} CsHopResult;

enum {
    CS_EXT_MD  = 0,
    CS_EXT_SB  = 1,
    CS_EXT_TXT = 2
};

typedef struct CsStore {
    wchar_t  notes_dir[MAX_PATH * 2];
    wchar_t  assets_dir[MAX_PATH * 2];
    wchar_t  meta_path[MAX_PATH * 2];
    int      default_ext;            /* CS_EXT_MD / CS_EXT_SB / CS_EXT_TXT */
    CsPage  *pages;
    int      count;
    int      cap;
} CsStore;

enum {
    CS_SORT_UPDATED = 0,
    CS_SORT_CREATED = 1,
    CS_SORT_TITLE   = 2,
    CS_SORT_LINKS   = 3
};

void cs_store_init(CsStore *st, const wchar_t *notes_dir);
void cs_store_free(CsStore *st);

/* Reload all .txt files from notes_dir and rebuild link graph */
int  cs_store_reload(CsStore *st);

/* Find page index by exact title (case-insensitive), or -1 */
int  cs_store_find(const CsStore *st, const wchar_t *title);

/* Create a new page (or return existing index if title already exists) */
int  cs_store_create_or_open(CsStore *st, const wchar_t *title, const wchar_t *initial_body);

/* Update page text (line 1 becomes title; handles rename safely on disk) and save to disk */
int  cs_store_save_page(CsStore *st, int idx, const wchar_t *full_text);

/* Toggle pin state and persist _meta.ini */
void cs_store_toggle_pin(CsStore *st, int idx);

/* Delete page file from disk and remove from index */
int  cs_store_delete_page(CsStore *st, int idx);

/* Rebuild backlink counts across all pages */
void cs_store_rebuild_backlinks(CsStore *st);

/* Compute 1-hop and 2-hop related pages for page_idx */
void cs_store_get_hops(const CsStore *st, int page_idx, CsHopResult *out);
void cs_hop_result_free(CsHopResult *r);

/* Filter & sort page indices for card grid (multi-word AND search over title/body/links) */
int  cs_store_query(const CsStore *st, const wchar_t *query, int sort_mode, int *out_indices, int max_out);

typedef struct CsGrepHit {
    int     page_idx;
    int     line_no;        /* 1-based line number */
    size_t  char_offset;    /* Offset in page->body (CRLF) */
    size_t  match_len;      /* Length of first matched term */
    wchar_t line_text[180]; /* Trimmed line snippet */
} CsGrepHit;

/* Ultra-fast in-memory line grep across all pages (multi-word AND) */
int  cs_store_grep(const CsStore *st, const wchar_t *query, int case_sensitive,
                   CsGrepHit *out_hits, int max_hits, int *total_matches);

typedef struct CsReminder {
    int     page_idx;
    int     line_no;
    size_t  char_offset;
    int     year, month, day;
    wchar_t kind;           /* '@', '!', '+', '-', '~', '.' */
    int     days_diff;      /* target_day - today_day */
    double  priority;       /* Higher floats to top (howm algorithm) */
    wchar_t text[180];
} CsReminder;

/* Collect howm-style [YYYY-MM-DD](@|!|+|-|~|.) reminders sorted by float/sink priority */
int  cs_store_collect_reminders(const CsStore *st, int include_done,
                                CsReminder *out, int max_out);

/* Save PNG/image bytes or copy image file into _assets/ and return relative token "./_assets/..." */
int  cs_store_copy_asset_file(const CsStore *st, const wchar_t *src_path, wchar_t *out_rel, size_t out_cap);
int  cs_store_save_dib_asset(const CsStore *st, HBITMAP hbm, wchar_t *out_rel, size_t out_cap);

/* Cosense (Scrapbox) official Export JSON import & export */
int  cs_store_import_cosense_json(CsStore *st, const wchar_t *json_path, int *imported_count, int convert_to_md);
int  cs_store_export_cosense_json(const CsStore *st, const wchar_t *json_path, int convert_md_to_cosense);

/* Bidirectional syntax converters (caller frees returned UTF-16 buffer) */
wchar_t *cs_convert_md_to_cosense(const wchar_t *text);
wchar_t *cs_convert_cosense_to_md(const wchar_t *text);

/* Import a single .md or .txt file into the store (returns page index or -1) */
int  cs_store_import_text_file(CsStore *st, const wchar_t *file_path);

/* Recursively import an Obsidian Vault folder (.md notes + embedded images + frontmatter tags) */
int  cs_store_import_obsidian_vault(CsStore *st, const wchar_t *vault_dir, int *imported_pages, int *imported_assets);

/* Export self-contained single-file HTML (offline view + mobile edit + JSON export for PC re-import) */
int  cs_store_export_html(const CsStore *st, const wchar_t *html_path);

/* Extract link target under character offset `pos` in `text`, returns 1 if found */
int  cs_extract_link_at(const wchar_t *text, size_t pos, wchar_t *out_link, size_t out_cap);

/* Decode text bytes (UTF-16 LE/BE BOM, UTF-8, or Shift-JIS/CP932) to UTF-16 */
wchar_t *cs_decode_text_auto(const char *raw, size_t len);

#endif /* COSENSE_STORE_H */
