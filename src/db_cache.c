#include "db_cache.h"
#include "sqlite3.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <time.h>

static char *db_wide_to_utf8(const wchar_t *w, int *out_len)
{
    int need;
    char *s;
    if (out_len) *out_len = 0;
    if (!w || !w[0]) return (char *)calloc(1, 1);
    need = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    if (need <= 0) return NULL;
    s = (char *)malloc((size_t)need);
    if (!s) return NULL;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s, need, NULL, NULL);
    if (out_len) *out_len = need - 1;
    return s;
}

static wchar_t *db_utf8_to_wide(const char *s, int len)
{
    int need;
    wchar_t *w;
    if (!s || len == 0) return (wchar_t *)calloc(1, sizeof(wchar_t));
    need = MultiByteToWideChar(CP_UTF8, 0, s, len, NULL, 0);
    if (need <= 0) return (wchar_t *)calloc(1, sizeof(wchar_t));
    w = (wchar_t *)malloc((size_t)(need + 1) * sizeof(wchar_t));
    if (!w) return NULL;
    MultiByteToWideChar(CP_UTF8, 0, s, len, w, need);
    w[need] = L'\0';
    return w;
}

static void db_utf8_to_wbuf(const char *s, wchar_t *dst, size_t cap)
{
    int n;
    if (!dst || cap == 0) return;
    if (!s || !s[0]) { dst[0] = L'\0'; return; }
    n = MultiByteToWideChar(CP_UTF8, 0, s, -1, dst, (int)cap);
    if (n <= 0) dst[0] = L'\0';
    else dst[cap - 1] = L'\0';
}

int db_cache_open(DbCache *db, const wchar_t *notes_dir)
{
    sqlite3 *sq = NULL;
    char *path_u8;
    int rc;

    if (!db || !notes_dir || !notes_dir[0]) return 0;
    memset(db, 0, sizeof(*db));
    _snwprintf(db->db_path, MAX_PATH * 2 - 1, L"%ls\\_hopnote.db", notes_dir);
    db->db_path[MAX_PATH * 2 - 1] = L'\0';

    path_u8 = db_wide_to_utf8(db->db_path, NULL);
    if (!path_u8) return 0;

    rc = sqlite3_open_v2(path_u8, &sq, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    free(path_u8);
    if (rc != SQLITE_OK || !sq) {
        if (sq) sqlite3_close(sq);
        return 0;
    }

    db->handle = sq;
    sqlite3_busy_timeout(sq, 2000);
    sqlite3_exec(sq, "PRAGMA journal_mode=WAL;", NULL, NULL, NULL);
    sqlite3_exec(sq, "PRAGMA synchronous=NORMAL;", NULL, NULL, NULL);
    sqlite3_exec(sq, "PRAGMA temp_store=MEMORY;", NULL, NULL, NULL);

    sqlite3_exec(sq,
        "CREATE TABLE IF NOT EXISTS pages ("
        "  filename TEXT PRIMARY KEY,"
        "  title    TEXT NOT NULL,"
        "  body     TEXT NOT NULL,"
        "  updated  INTEGER NOT NULL,"
        "  deleted  INTEGER NOT NULL DEFAULT 0"
        ");"
        "CREATE TABLE IF NOT EXISTS revisions ("
        "  id       INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  filename TEXT NOT NULL,"
        "  title    TEXT NOT NULL,"
        "  body     TEXT NOT NULL,"
        "  saved_at INTEGER NOT NULL,"
        "  reason   TEXT NOT NULL"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_rev_file ON revisions(filename, saved_at DESC);",
        NULL, NULL, NULL);

    rc = sqlite3_exec(sq,
        "CREATE VIRTUAL TABLE IF NOT EXISTS pages_fts USING fts5("
        "  filename UNINDEXED, title, body, tokenize='trigram'"
        ");",
        NULL, NULL, NULL);
    db->fts5_ready = (rc == SQLITE_OK) ? 1 : 0;
    return 1;
}

void db_cache_close(DbCache *db)
{
    if (!db) return;
    if (db->handle) {
        sqlite3_close((sqlite3 *)db->handle);
        db->handle = NULL;
    }
    db->fts5_ready = 0;
}

static void db_upsert_page_stmt(
    sqlite3 *sq, int fts5_ready,
    sqlite3_stmt *st_ups, sqlite3_stmt *st_fdel, sqlite3_stmt *st_fins,
    const CsPage *p)
{
    char *fn_u8 = db_wide_to_utf8(p->filename, NULL);
    char *ti_u8 = db_wide_to_utf8(p->title, NULL);
    char *bo_u8 = db_wide_to_utf8(p->body ? p->body : L"", NULL);
    (void)sq;
    if (fn_u8 && ti_u8 && bo_u8) {
        sqlite3_reset(st_ups);
        sqlite3_bind_text(st_ups, 1, fn_u8, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st_ups, 2, ti_u8, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st_ups, 3, bo_u8, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(st_ups, 4, p->updated);
        sqlite3_step(st_ups);

        if (fts5_ready && st_fdel && st_fins) {
            sqlite3_reset(st_fdel);
            sqlite3_bind_text(st_fdel, 1, fn_u8, -1, SQLITE_TRANSIENT);
            sqlite3_step(st_fdel);

            sqlite3_reset(st_fins);
            sqlite3_bind_text(st_fins, 1, fn_u8, -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(st_fins, 2, ti_u8, -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(st_fins, 3, bo_u8, -1, SQLITE_TRANSIENT);
            sqlite3_step(st_fins);
        }
    }
    free(fn_u8);
    free(ti_u8);
    free(bo_u8);
}

void db_cache_sync_store(DbCache *db, const CsStore *st)
{
    sqlite3 *sq;
    sqlite3_stmt *st_sel = NULL, *st_ups = NULL, *st_fdel = NULL, *st_fins = NULL;
    sqlite3_stmt *st_all = NULL, *st_mdel = NULL;
    int i;

    if (!db || !db->handle || !st) return;
    sq = (sqlite3 *)db->handle;

    sqlite3_exec(sq, "BEGIN IMMEDIATE;", NULL, NULL, NULL);

    sqlite3_prepare_v2(sq, "SELECT updated, deleted FROM pages WHERE filename = ?1;", -1, &st_sel, NULL);
    sqlite3_prepare_v2(sq,
        "INSERT INTO pages(filename, title, body, updated, deleted) VALUES(?1,?2,?3,?4,0) "
        "ON CONFLICT(filename) DO UPDATE SET title=excluded.title, body=excluded.body, updated=excluded.updated, deleted=0;",
        -1, &st_ups, NULL);
    if (db->fts5_ready) {
        sqlite3_prepare_v2(sq, "DELETE FROM pages_fts WHERE filename = ?1;", -1, &st_fdel, NULL);
        sqlite3_prepare_v2(sq, "INSERT INTO pages_fts(filename, title, body) VALUES(?1,?2,?3);", -1, &st_fins, NULL);
    }

    for (i = 0; i < st->count; i++) {
        const CsPage *p = &st->pages[i];
        char *fn_u8 = db_wide_to_utf8(p->filename, NULL);
        int need_update = 1;
        if (fn_u8 && st_sel) {
            sqlite3_reset(st_sel);
            sqlite3_bind_text(st_sel, 1, fn_u8, -1, SQLITE_TRANSIENT);
            if (sqlite3_step(st_sel) == SQLITE_ROW) {
                int64_t db_upd = sqlite3_column_int64(st_sel, 0);
                int db_del = sqlite3_column_int(st_sel, 1);
                if (db_upd == p->updated && db_del == 0)
                    need_update = 0;
            }
        }
        free(fn_u8);
        if (need_update && st_ups)
            db_upsert_page_stmt(sq, db->fts5_ready, st_ups, st_fdel, st_fins, p);
    }

    /* Mark DB pages whose files no longer exist on disk as deleted=1 (preserving body for recovery) */
    if (sqlite3_prepare_v2(sq, "SELECT filename FROM pages WHERE deleted = 0;", -1, &st_all, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(sq, "UPDATE pages SET deleted = 1 WHERE filename = ?1;", -1, &st_mdel, NULL) == SQLITE_OK) {
        while (sqlite3_step(st_all) == SQLITE_ROW) {
            const char *fn_u8 = (const char *)sqlite3_column_text(st_all, 0);
            if (!fn_u8) continue;
            {
                wchar_t wfn[MAX_PATH];
                int found = 0;
                db_utf8_to_wbuf(fn_u8, wfn, MAX_PATH);
                for (i = 0; i < st->count; i++) {
                    if (_wcsicmp(st->pages[i].filename, wfn) == 0) {
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    sqlite3_reset(st_mdel);
                    sqlite3_bind_text(st_mdel, 1, fn_u8, -1, SQLITE_TRANSIENT);
                    sqlite3_step(st_mdel);
                    if (db->fts5_ready && st_fdel) {
                        sqlite3_reset(st_fdel);
                        sqlite3_bind_text(st_fdel, 1, fn_u8, -1, SQLITE_TRANSIENT);
                        sqlite3_step(st_fdel);
                    }
                }
            }
        }
    }

    if (st_sel)  sqlite3_finalize(st_sel);
    if (st_ups)  sqlite3_finalize(st_ups);
    if (st_fdel) sqlite3_finalize(st_fdel);
    if (st_fins) sqlite3_finalize(st_fins);
    if (st_all)  sqlite3_finalize(st_all);
    if (st_mdel) sqlite3_finalize(st_mdel);

    sqlite3_exec(sq, "COMMIT;", NULL, NULL, NULL);
}

static void db_insert_revision(sqlite3 *sq, const wchar_t *filename, const wchar_t *title,
                               const wchar_t *body, const char *reason, int throttle_sec)
{
    char *fn_u8, *ti_u8, *bo_u8;
    int64_t now = (int64_t)time(NULL);
    sqlite3_stmt *st = NULL;

    if (!sq || !filename || !filename[0] || !body) return;
    fn_u8 = db_wide_to_utf8(filename, NULL);
    ti_u8 = db_wide_to_utf8(title ? title : L"", NULL);
    bo_u8 = db_wide_to_utf8(body, NULL);
    if (!fn_u8 || !ti_u8 || !bo_u8) {
        free(fn_u8); free(ti_u8); free(bo_u8);
        return;
    }

    if (throttle_sec > 0) {
        if (sqlite3_prepare_v2(sq,
                "SELECT saved_at FROM revisions WHERE filename = ?1 ORDER BY saved_at DESC LIMIT 1;",
                -1, &st, NULL) == SQLITE_OK) {
            sqlite3_bind_text(st, 1, fn_u8, -1, SQLITE_TRANSIENT);
            if (sqlite3_step(st) == SQLITE_ROW) {
                int64_t prev_t = sqlite3_column_int64(st, 0);
                if (now - prev_t < throttle_sec) {
                    sqlite3_finalize(st);
                    free(fn_u8); free(ti_u8); free(bo_u8);
                    return;
                }
            }
            sqlite3_finalize(st);
            st = NULL;
        }
    }

    if (sqlite3_prepare_v2(sq,
            "INSERT INTO revisions(filename, title, body, saved_at, reason) VALUES(?1,?2,?3,?4,?5);",
            -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, fn_u8, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st, 2, ti_u8, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st, 3, bo_u8, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(st, 4, now);
        sqlite3_bind_text(st, 5, reason ? reason : "edit", -1, SQLITE_STATIC);
        sqlite3_step(st);
        sqlite3_finalize(st);
    }

    free(fn_u8);
    free(ti_u8);
    free(bo_u8);
}

void db_cache_record_save(DbCache *db, const CsPage *p, const wchar_t *old_body)
{
    sqlite3 *sq;
    sqlite3_stmt *st_ups = NULL, *st_fdel = NULL, *st_fins = NULL;

    if (!db || !db->handle || !p) return;
    sq = (sqlite3 *)db->handle;

    sqlite3_exec(sq, "BEGIN IMMEDIATE;", NULL, NULL, NULL);

    if (old_body && old_body[0] && (!p->body || wcscmp(old_body, p->body) != 0)) {
        db_insert_revision(sq, p->filename, p->title, old_body, "edit", 60);
    }

    sqlite3_prepare_v2(sq,
        "INSERT INTO pages(filename, title, body, updated, deleted) VALUES(?1,?2,?3,?4,0) "
        "ON CONFLICT(filename) DO UPDATE SET title=excluded.title, body=excluded.body, updated=excluded.updated, deleted=0;",
        -1, &st_ups, NULL);
    if (db->fts5_ready) {
        sqlite3_prepare_v2(sq, "DELETE FROM pages_fts WHERE filename = ?1;", -1, &st_fdel, NULL);
        sqlite3_prepare_v2(sq, "INSERT INTO pages_fts(filename, title, body) VALUES(?1,?2,?3);", -1, &st_fins, NULL);
    }
    if (st_ups)
        db_upsert_page_stmt(sq, db->fts5_ready, st_ups, st_fdel, st_fins, p);

    if (st_ups)  sqlite3_finalize(st_ups);
    if (st_fdel) sqlite3_finalize(st_fdel);
    if (st_fins) sqlite3_finalize(st_fins);
    sqlite3_exec(sq, "COMMIT;", NULL, NULL, NULL);
}

void db_cache_record_delete(DbCache *db, const CsPage *p)
{
    sqlite3 *sq;
    char *fn_u8;
    sqlite3_stmt *st = NULL;

    if (!db || !db->handle || !p) return;
    sq = (sqlite3 *)db->handle;

    sqlite3_exec(sq, "BEGIN IMMEDIATE;", NULL, NULL, NULL);
    if (p->body && p->body[0])
        db_insert_revision(sq, p->filename, p->title, p->body, "delete", 0);

    fn_u8 = db_wide_to_utf8(p->filename, NULL);
    if (fn_u8) {
        if (sqlite3_prepare_v2(sq, "UPDATE pages SET deleted = 1 WHERE filename = ?1;", -1, &st, NULL) == SQLITE_OK) {
            sqlite3_bind_text(st, 1, fn_u8, -1, SQLITE_TRANSIENT);
            sqlite3_step(st);
            sqlite3_finalize(st);
            st = NULL;
        }
        if (db->fts5_ready &&
            sqlite3_prepare_v2(sq, "DELETE FROM pages_fts WHERE filename = ?1;", -1, &st, NULL) == SQLITE_OK) {
            sqlite3_bind_text(st, 1, fn_u8, -1, SQLITE_TRANSIENT);
            sqlite3_step(st);
            sqlite3_finalize(st);
        }
        free(fn_u8);
    }
    sqlite3_exec(sq, "COMMIT;", NULL, NULL, NULL);
}

/* Local line scanner for candidate pages returned by FTS5 */
static inline wchar_t db_wlower(wchar_t c)
{
    if (c >= L'A' && c <= L'Z') return (wchar_t)(c + 32);
    return (c < 128) ? c : towlower(c);
}

static const wchar_t *db_find_range(
    const wchar_t *hay, const wchar_t *hay_end,
    const wchar_t *needle, size_t nlen, int cs)
{
    const wchar_t *limit;
    wchar_t n0;
    if (nlen == 0 || !hay || hay + nlen > hay_end) return NULL;
    limit = hay_end - nlen;
    n0 = needle[0];
    if (cs) {
        const wchar_t *p = hay;
        while (p <= limit) {
            if (*p == n0 && (nlen == 1 || memcmp(p + 1, needle + 1, (nlen - 1) * sizeof(wchar_t)) == 0))
                return p;
            p++;
        }
    } else {
        wchar_t n0_up = (n0 >= L'a' && n0 <= L'z') ? (wchar_t)(n0 - 32) : towupper(n0);
        const wchar_t *p = hay;
        while (p <= limit) {
            wchar_t c = *p;
            if (c == n0 || c == n0_up) {
                size_t j;
                for (j = 1; j < nlen; j++)
                    if (db_wlower(p[j]) != needle[j]) break;
                if (j == nlen) return p;
            }
            p++;
        }
    }
    return NULL;
}

int db_cache_grep(DbCache *db, const CsStore *st, const wchar_t *query, int case_sensitive,
                  CsGrepHit *out_hits, int max_hits, int *total_matches, int *used_fts5)
{
    wchar_t terms[8][128];
    size_t  tlens[8];
    int     tcnt = 0;
    int     has_trigram = 0;
    char    fts_q[1024];
    size_t  fq_len = 0;
    sqlite3 *sq;
    sqlite3_stmt *stmt = NULL;
    int written = 0, total = 0;

    if (used_fts5) *used_fts5 = 0;
    if (total_matches) *total_matches = 0;
    if (!st || !query || !query[0]) return 0;

    /* Tokenize query */
    {
        const wchar_t *p = query;
        while (*p && tcnt < 8) {
            size_t n = 0;
            while (*p == L' ' || *p == L'\t' || *p == L'\u3000') p++;
            if (!*p) break;
            while (*p && *p != L' ' && *p != L'\t' && *p != L'\u3000' && n + 1 < 128) {
                terms[tcnt][n++] = case_sensitive ? *p : db_wlower(*p);
                p++;
            }
            terms[tcnt][n] = L'\0';
            tlens[tcnt] = n;
            if (n >= 3) has_trigram = 1;
            if (n > 0) tcnt++;
        }
    }
    if (tcnt == 0) return 0;

    /* Fall back to in-memory grep for 1-2 char queries (trigram needs >= 3 chars) or if DB/FTS5 unavailable */
    if (!db || !db->handle || !db->fts5_ready || !has_trigram) {
        return cs_store_grep(st, query, case_sensitive, out_hits, max_hits, total_matches);
    }

    /* Build FTS5 MATCH expression: "term1" "term2" ... for all terms >= 3 chars */
    fts_q[0] = '\0';
    {
        int ti;
        for (ti = 0; ti < tcnt; ti++) {
            char *u8;
            const char *s;
            if (tlens[ti] < 3) continue;
            u8 = db_wide_to_utf8(terms[ti], NULL);
            if (!u8) continue;
            if (fq_len > 0 && fq_len + 2 < sizeof(fts_q)) fts_q[fq_len++] = ' ';
            if (fq_len + 2 < sizeof(fts_q)) fts_q[fq_len++] = '"';
            for (s = u8; *s && fq_len + 4 < sizeof(fts_q); s++) {
                if (*s == '"') fts_q[fq_len++] = '"';
                fts_q[fq_len++] = *s;
            }
            if (fq_len + 2 < sizeof(fts_q)) fts_q[fq_len++] = '"';
            fts_q[fq_len] = '\0';
            free(u8);
        }
    }
    if (!fts_q[0]) {
        return cs_store_grep(st, query, case_sensitive, out_hits, max_hits, total_matches);
    }

    sq = (sqlite3 *)db->handle;
    if (sqlite3_prepare_v2(sq,
            "SELECT filename FROM pages_fts WHERE pages_fts MATCH ?1;",
            -1, &stmt, NULL) != SQLITE_OK) {
        return cs_store_grep(st, query, case_sensitive, out_hits, max_hits, total_matches);
    }

    sqlite3_bind_text(stmt, 1, fts_q, -1, SQLITE_TRANSIENT);
    if (used_fts5) *used_fts5 = 1;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *fn_u8 = (const char *)sqlite3_column_text(stmt, 0);
        wchar_t wfn[MAX_PATH];
        int pi = -1, k;
        if (!fn_u8) continue;
        db_utf8_to_wbuf(fn_u8, wfn, MAX_PATH);
        for (k = 0; k < st->count; k++) {
            if (_wcsicmp(st->pages[k].filename, wfn) == 0) {
                pi = k;
                break;
            }
        }
        if (pi < 0) continue;

        /* Scan exact lines in matched candidate page */
        {
            const CsPage *pg = &st->pages[pi];
            const wchar_t *body = pg->body;
            const wchar_t *body_end = body ? (body + pg->body_len) : NULL;
            const wchar_t *scan = body;
            const wchar_t *line_cursor = body;
            int line_no = 1;
            if (!body || pg->body_len == 0) continue;

            while (scan < body_end) {
                const wchar_t *m = db_find_range(scan, body_end, terms[0], tlens[0], case_sensitive);
                const wchar_t *ls, *le;
                int ti, all_ok = 1;
                if (!m) break;

                ls = m;
                while (ls > body && ls[-1] != L'\n' && ls[-1] != L'\r') ls--;
                le = m + tlens[0];
                while (le < body_end && *le != L'\n' && *le != L'\r') le++;

                while (line_cursor < ls) {
                    if (*line_cursor == L'\n') line_no++;
                    line_cursor++;
                }

                for (ti = 1; ti < tcnt; ti++) {
                    if (!db_find_range(ls, le, terms[ti], tlens[ti], case_sensitive)) {
                        all_ok = 0;
                        break;
                    }
                }

                if (all_ok) {
                    total++;
                    if (out_hits && written < max_hits) {
                        CsGrepHit *h = &out_hits[written++];
                        const wchar_t *ts = ls;
                        size_t slen, clen;
                        h->page_idx    = pi;
                        h->line_no     = line_no;
                        h->char_offset = (size_t)(m - body);
                        h->match_len   = tlens[0];
                        while (ts < le && (*ts == L' ' || *ts == L'\t')) ts++;
                        slen = (size_t)(le - ts);
                        clen = (slen < 179) ? slen : 179;
                        memcpy(h->line_text, ts, clen * sizeof(wchar_t));
                        h->line_text[clen] = L'\0';
                    }
                }

                scan = le;
                if (scan < body_end && *scan == L'\r') scan++;
                if (scan < body_end && *scan == L'\n') scan++;
            }
        }
    }

    sqlite3_finalize(stmt);
    if (total_matches) *total_matches = total;
    return written;
}

int db_cache_list_revisions(DbCache *db, const wchar_t *filename_or_null, DbRevItem *out, int max_out)
{
    sqlite3 *sq;
    sqlite3_stmt *stmt = NULL;
    int cnt = 0;

    if (!db || !db->handle || !out || max_out <= 0) return 0;
    sq = (sqlite3 *)db->handle;

    if (filename_or_null && filename_or_null[0]) {
        char *fn_u8 = db_wide_to_utf8(filename_or_null, NULL);
        if (!fn_u8) return 0;
        if (sqlite3_prepare_v2(sq,
                "SELECT id, saved_at, filename, title, reason, substr(body, 1, 240) "
                "FROM revisions WHERE filename = ?1 ORDER BY saved_at DESC, id DESC LIMIT ?2;",
                -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, fn_u8, -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 2, max_out);
        }
        free(fn_u8);
    } else {
        if (sqlite3_prepare_v2(sq,
                "SELECT id, saved_at, filename, title, reason, substr(body, 1, 240) "
                "FROM revisions ORDER BY saved_at DESC, id DESC LIMIT ?1;",
                -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_int(stmt, 1, max_out);
        }
    }
    if (!stmt) return 0;

    while (cnt < max_out && sqlite3_step(stmt) == SQLITE_ROW) {
        DbRevItem *r = &out[cnt++];
        const char *fn = (const char *)sqlite3_column_text(stmt, 2);
        const char *ti = (const char *)sqlite3_column_text(stmt, 3);
        const char *rs = (const char *)sqlite3_column_text(stmt, 4);
        const char *sn = (const char *)sqlite3_column_text(stmt, 5);
        size_t i;
        memset(r, 0, sizeof(*r));
        r->id       = sqlite3_column_int64(stmt, 0);
        r->saved_at = sqlite3_column_int64(stmt, 1);
        db_utf8_to_wbuf(fn, r->filename, MAX_PATH);
        db_utf8_to_wbuf(ti, r->title, CS_MAX_TITLE);
        db_utf8_to_wbuf(rs, r->reason, 32);
        db_utf8_to_wbuf(sn, r->snippet, 120);
        for (i = 0; r->snippet[i]; i++) {
            if (r->snippet[i] == L'\r' || r->snippet[i] == L'\n')
                r->snippet[i] = L' ';
        }
    }
    sqlite3_finalize(stmt);
    return cnt;
}

wchar_t *db_cache_load_revision_body(DbCache *db, int64_t rev_id, wchar_t *out_title, size_t title_cap)
{
    sqlite3 *sq;
    sqlite3_stmt *stmt = NULL;
    wchar_t *body = NULL;

    if (!db || !db->handle) return NULL;
    sq = (sqlite3 *)db->handle;

    if (sqlite3_prepare_v2(sq,
            "SELECT title, body FROM revisions WHERE id = ?1;",
            -1, &stmt, NULL) != SQLITE_OK)
        return NULL;
    sqlite3_bind_int64(stmt, 1, rev_id);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *ti = (const char *)sqlite3_column_text(stmt, 0);
        const char *bo = (const char *)sqlite3_column_text(stmt, 1);
        int blen = sqlite3_column_bytes(stmt, 1);
        if (out_title && title_cap > 0)
            db_utf8_to_wbuf(ti, out_title, title_cap);
        body = db_utf8_to_wide(bo, blen);
    }
    sqlite3_finalize(stmt);
    return body;
}

int db_cache_restore_all_to_dir(DbCache *db, const wchar_t *target_dir, int include_deleted)
{
    sqlite3 *sq;
    sqlite3_stmt *stmt = NULL;
    const char *sql;
    int restored = 0;

    if (!db || !db->handle || !target_dir || !target_dir[0]) return 0;
    CreateDirectoryW(target_dir, NULL);
    sq = (sqlite3 *)db->handle;

    sql = include_deleted
        ? "SELECT filename, body FROM pages;"
        : "SELECT filename, body FROM pages WHERE deleted = 0;";
    if (sqlite3_prepare_v2(sq, sql, -1, &stmt, NULL) != SQLITE_OK)
        return 0;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *fn = (const char *)sqlite3_column_text(stmt, 0);
        const char *bo = (const char *)sqlite3_column_text(stmt, 1);
        int blen = sqlite3_column_bytes(stmt, 1);
        wchar_t wfn[MAX_PATH], full[MAX_PATH * 2];
        HANDLE h;
        if (!fn || !fn[0] || !bo) continue;
        db_utf8_to_wbuf(fn, wfn, MAX_PATH);
        if (wcschr(wfn, L'\\') || wcschr(wfn, L'/')) continue;
        _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", target_dir, wfn);
        full[MAX_PATH * 2 - 1] = L'\0';
        h = CreateFileW(full, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            DWORD wr = 0;
            if (blen > 0) WriteFile(h, bo, (DWORD)blen, &wr, NULL);
            CloseHandle(h);
            restored++;
        }
    }
    sqlite3_finalize(stmt);
    return restored;
}

int db_cache_backup_file(DbCache *db, const wchar_t *dest_db_path)
{
    sqlite3 *src, *dst = NULL;
    sqlite3_backup *bak;
    char *dst_u8;
    int rc, ok = 0;

    if (!db || !db->handle || !dest_db_path || !dest_db_path[0]) return 0;
    src = (sqlite3 *)db->handle;
    dst_u8 = db_wide_to_utf8(dest_db_path, NULL);
    if (!dst_u8) return 0;

    rc = sqlite3_open_v2(dst_u8, &dst, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    free(dst_u8);
    if (rc != SQLITE_OK || !dst) {
        if (dst) sqlite3_close(dst);
        return 0;
    }

    bak = sqlite3_backup_init(dst, "main", src, "main");
    if (bak) {
        sqlite3_backup_step(bak, -1);
        rc = sqlite3_backup_finish(bak);
        if (rc == SQLITE_OK) ok = 1;
    }
    sqlite3_close(dst);
    return ok;
}

int db_cache_open_file_ro(DbCache *db, const wchar_t *db_file_path)
{
    sqlite3 *sq = NULL;
    char *path_u8;
    int rc;

    if (!db || !db_file_path || !db_file_path[0]) return 0;
    memset(db, 0, sizeof(*db));
    wcsncpy(db->db_path, db_file_path, MAX_PATH * 2 - 1);
    db->db_path[MAX_PATH * 2 - 1] = L'\0';

    path_u8 = db_wide_to_utf8(db->db_path, NULL);
    if (!path_u8) return 0;
    rc = sqlite3_open_v2(path_u8, &sq, SQLITE_OPEN_READONLY, NULL);
    free(path_u8);
    if (rc != SQLITE_OK || !sq) {
        if (sq) sqlite3_close(sq);
        return 0;
    }
    db->handle = sq;
    sqlite3_busy_timeout(sq, 2000);
    return 1;
}

int db_cache_list_pages(DbCache *db, DbRevItem *out, int max_out)
{
    sqlite3 *sq;
    sqlite3_stmt *stmt = NULL;
    int cnt = 0;

    if (!db || !db->handle || !out || max_out <= 0) return 0;
    sq = (sqlite3 *)db->handle;

    if (sqlite3_prepare_v2(sq,
            "SELECT rowid, updated, filename, title, deleted, substr(body, 1, 140) "
            "FROM pages ORDER BY updated DESC LIMIT ?;", -1, &stmt, NULL) != SQLITE_OK)
        return 0;
    sqlite3_bind_int(stmt, 1, max_out);

    while (cnt < max_out && sqlite3_step(stmt) == SQLITE_ROW) {
        DbRevItem *it = &out[cnt++];
        const char *fn = (const char *)sqlite3_column_text(stmt, 2);
        const char *ti = (const char *)sqlite3_column_text(stmt, 3);
        int del = sqlite3_column_int(stmt, 4);
        const char *sn = (const char *)sqlite3_column_text(stmt, 5);
        size_t i;
        memset(it, 0, sizeof(*it));
        it->id = sqlite3_column_int64(stmt, 0);
        it->saved_at = sqlite3_column_int64(stmt, 1);
        db_utf8_to_wbuf(fn, it->filename, MAX_PATH);
        db_utf8_to_wbuf(ti, it->title, CS_MAX_TITLE);
        wcscpy(it->reason, del ? L"deleted" : L"active");
        db_utf8_to_wbuf(sn, it->snippet, 120);
        for (i = 0; it->snippet[i]; i++) {
            if (it->snippet[i] == L'\r' || it->snippet[i] == L'\n') it->snippet[i] = L' ';
        }
    }
    sqlite3_finalize(stmt);
    return cnt;
}

wchar_t *db_cache_load_page_body(DbCache *db, int64_t rowid, wchar_t *out_title, size_t title_cap)
{
    sqlite3 *sq;
    sqlite3_stmt *stmt = NULL;
    wchar_t *body = NULL;

    if (!db || !db->handle) return NULL;
    sq = (sqlite3 *)db->handle;
    if (sqlite3_prepare_v2(sq, "SELECT title, body FROM pages WHERE rowid=?;", -1, &stmt, NULL) != SQLITE_OK)
        return NULL;
    sqlite3_bind_int64(stmt, 1, rowid);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *ti = (const char *)sqlite3_column_text(stmt, 0);
        const char *bo = (const char *)sqlite3_column_text(stmt, 1);
        int blen = sqlite3_column_bytes(stmt, 1);
        if (out_title && title_cap > 0) db_utf8_to_wbuf(ti, out_title, title_cap);
        body = db_utf8_to_wide(bo, blen);
    }
    sqlite3_finalize(stmt);
    return body;
}

static int64_t db_file_size_bytes(const wchar_t *path)
{
    WIN32_FILE_ATTRIBUTE_DATA fad;
    ULARGE_INTEGER uli;
    if (!path || !path[0]) return 0;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &fad)) return 0;
    uli.LowPart = fad.nFileSizeLow;
    uli.HighPart = fad.nFileSizeHigh;
    return (int64_t)uli.QuadPart;
}

void db_cache_get_stats(DbCache *db, int *out_active, int *out_deleted, int *out_revs, int64_t *out_bytes)
{
    sqlite3 *sq;
    sqlite3_stmt *stmt = NULL;
    int act = 0, del = 0, rev = 0;
    int64_t bytes = 0;

    if (out_active)  *out_active = 0;
    if (out_deleted) *out_deleted = 0;
    if (out_revs)    *out_revs = 0;
    if (out_bytes)   *out_bytes = 0;
    if (!db || !db->handle) return;
    sq = (sqlite3 *)db->handle;

    if (sqlite3_prepare_v2(sq, "SELECT COUNT(*) FROM pages WHERE deleted = 0;", -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) act = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
    }
    if (sqlite3_prepare_v2(sq, "SELECT COUNT(*) FROM pages WHERE deleted != 0;", -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) del = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
    }
    if (sqlite3_prepare_v2(sq, "SELECT COUNT(*) FROM revisions;", -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) rev = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
    }
    bytes = db_file_size_bytes(db->db_path);
    {
        wchar_t wal_path[MAX_PATH * 2 + 8];
        _snwprintf(wal_path, MAX_PATH * 2 + 7, L"%ls-wal", db->db_path);
        wal_path[MAX_PATH * 2 + 7] = L'\0';
        bytes += db_file_size_bytes(wal_path);
    }

    if (out_active)  *out_active = act;
    if (out_deleted) *out_deleted = del;
    if (out_revs)    *out_revs = rev;
    if (out_bytes)   *out_bytes = bytes;
}

int db_cache_compact(DbCache *db, int purge_deleted, int keep_revs_per_page,
                     int *out_purged_pages, int *out_purged_revs)
{
    sqlite3 *sq;
    int p_pages = 0, p_revs = 0;

    if (out_purged_pages) *out_purged_pages = 0;
    if (out_purged_revs)  *out_purged_revs = 0;
    if (!db || !db->handle) return 0;
    sq = (sqlite3 *)db->handle;

    if (purge_deleted) {
        sqlite3_exec(sq, "BEGIN IMMEDIATE;", NULL, NULL, NULL);
        if (sqlite3_exec(sq, "DELETE FROM pages WHERE deleted != 0;", NULL, NULL, NULL) == SQLITE_OK)
            p_pages += sqlite3_changes(sq);
        if (sqlite3_exec(sq,
                "DELETE FROM revisions WHERE reason = 'delete' OR "
                "filename NOT IN (SELECT filename FROM pages WHERE deleted = 0);",
                NULL, NULL, NULL) == SQLITE_OK)
            p_revs += sqlite3_changes(sq);
        if (keep_revs_per_page > 0) {
            char sql[256];
            snprintf(sql, sizeof(sql),
                "DELETE FROM revisions WHERE id NOT IN ("
                "SELECT id FROM ("
                "SELECT id, ROW_NUMBER() OVER (PARTITION BY filename ORDER BY saved_at DESC, id DESC) AS rn "
                "FROM revisions) WHERE rn <= %d);",
                keep_revs_per_page);
            if (sqlite3_exec(sq, sql, NULL, NULL, NULL) == SQLITE_OK)
                p_revs += sqlite3_changes(sq);
        }
        sqlite3_exec(sq, "COMMIT;", NULL, NULL, NULL);
    }

    if (db->fts5_ready)
        sqlite3_exec(sq, "INSERT INTO pages_fts(pages_fts) VALUES('optimize');", NULL, NULL, NULL);
    sqlite3_exec(sq, "PRAGMA wal_checkpoint(TRUNCATE);", NULL, NULL, NULL);
    if (sqlite3_exec(sq, "VACUUM;", NULL, NULL, NULL) != SQLITE_OK)
        return 0;
    sqlite3_exec(sq, "PRAGMA wal_checkpoint(TRUNCATE);", NULL, NULL, NULL);

    if (out_purged_pages) *out_purged_pages = p_pages;
    if (out_purged_revs)  *out_purged_revs = p_revs;
    return 1;
}
