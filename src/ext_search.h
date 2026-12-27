#ifndef HOPNOTE_EXT_SEARCH_H
#define HOPNOTE_EXT_SEARCH_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stddef.h>
#include "store.h"

/* Initialize dynamic regex (onigmo.dll -> bregonig.dll) & migemo.dll loader.
 * Searches exe_dir, exe_dir\dll, and optional extra_dir (e.g. Paper Plane xUI folder). */
void ext_search_init(const wchar_t *exe_dir, const wchar_t *extra_dir);
void ext_search_shutdown(void);

/* Backend status queries */
const wchar_t *ext_regex_backend_name(void); /* L"onigmo.dll", L"bregonig.dll", or NULL */
int            ext_migemo_is_ready(void);

/* Compiled regex handle */
typedef struct ExtRegex ExtRegex;

ExtRegex *ext_regex_compile(const wchar_t *pattern, int case_sensitive);
int       ext_regex_search(ExtRegex *rx, const wchar_t *text, size_t len,
                           size_t *out_start, size_t *out_len);
void      ext_regex_free(ExtRegex *rx);

/* Convert ASCII query via migemo.dll to a UTF-16 regex pattern (caller free()s) */
wchar_t  *ext_migemo_query_w(const wchar_t *ascii_query);

/* Grep across all pages in CsStore using regex and/or Migemo */
int       ext_grep_store(const CsStore *st, const wchar_t *query,
                         int case_sensitive, int use_regex, int use_migemo,
                         CsGrepHit *out, int max_out, int *out_total);

/* Check whether a single page matches a space-separated query with Migemo support */
int       ext_page_matches_migemo(const CsPage *p, const wchar_t *query);

#endif /* HOPNOTE_EXT_SEARCH_H */
