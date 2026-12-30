#ifndef HOPNOTE_DB_CACHE_H
#define HOPNOTE_DB_CACHE_H

#include "store.h"
#include <stdint.h>

typedef struct DbCache {
    void   *handle;            /* sqlite3* */
    wchar_t db_path[MAX_PATH * 2];
    int     fts5_ready;
} DbCache;

typedef struct DbRevItem {
    int64_t id;
    int64_t saved_at;
    wchar_t filename[MAX_PATH];
    wchar_t title[CS_MAX_TITLE];
    wchar_t reason[32];        /* L"edit" / L"delete" / L"snapshot" */
    wchar_t snippet[120];
} DbRevItem;

/* Open or create <notes_dir>\_hopnote.db with WAL + FTS5 trigram index + revisions table */
int  db_cache_open(DbCache *db, const wchar_t *notes_dir);
/* Open an arbitrary external .db backup file (read-only) */
int  db_cache_open_file_ro(DbCache *db, const wchar_t *db_file_path);
void db_cache_close(DbCache *db);

/* List pages from pages table (id = rowid, reason = "active" or "deleted") */
int  db_cache_list_pages(DbCache *db, DbRevItem *out, int max_out);
/* Load full UTF-16 body for a page rowid from pages table */
wchar_t *db_cache_load_page_body(DbCache *db, int64_t rowid, wchar_t *out_title, size_t title_cap);

/* Incrementally sync CsStore pages into SQLite cache & FTS5 index (marks missing files deleted=1) */
void db_cache_sync_store(DbCache *db, const CsStore *st);

/* Record a page save: stores previous body in revisions (throttled per 60s) and updates cache + FTS5 */
void db_cache_record_save(DbCache *db, const CsPage *p, const wchar_t *old_body);

/* Record a page deletion: archives body to revisions (reason='delete') and marks deleted=1 */
void db_cache_record_delete(DbCache *db, const CsPage *p);

/* Hybrid FTS5 trigram + exact line grep. Sets *used_fts5=1 when FTS5 accelerated the query. */
int  db_cache_grep(DbCache *db, const CsStore *st, const wchar_t *query, int case_sensitive,
                   CsGrepHit *out_hits, int max_hits, int *total_matches, int *used_fts5);

/* List recent revisions (if filename_or_null is NULL, lists across all pages including deleted) */
int  db_cache_list_revisions(DbCache *db, const wchar_t *filename_or_null, DbRevItem *out, int max_out);

/* Load full UTF-16 body for a revision ID (caller must free returned pointer) */
wchar_t *db_cache_load_revision_body(DbCache *db, int64_t rev_id, wchar_t *out_title, size_t title_cap);

/* Restore all pages from DB into target_dir as UTF-8 text files. Returns restored page count. */
int  db_cache_restore_all_to_dir(DbCache *db, const wchar_t *target_dir, int include_deleted);

/* Online backup of SQLite DB to dest_db_path (safe while running). Returns 1 on success. */
int  db_cache_backup_file(DbCache *db, const wchar_t *dest_db_path);

/* Inspect DB stats (active pages, deleted/trash pages, revisions, total DB bytes) */
void db_cache_get_stats(DbCache *db, int *out_active, int *out_deleted, int *out_revs, int64_t *out_bytes);

/* Compact DB: optionally purge deleted pages & trim old revisions, then WAL checkpoint + VACUUM */
int  db_cache_compact(DbCache *db, int purge_deleted, int keep_revs_per_page,
                      int *out_purged_pages, int *out_purged_revs);

#endif /* HOPNOTE_DB_CACHE_H */
