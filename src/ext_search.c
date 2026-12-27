#include "ext_search.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* -------------------------------------------------------------------------
 * Onigmo C API (64-bit onigmo.dll)
 * ------------------------------------------------------------------------- */
typedef struct OnigRegion {
    int       allocated;
    int       num_regs;
    ptrdiff_t *beg;
    ptrdiff_t *end;
    void      *history_root;
} OnigRegion;

typedef int        (*PFN_onig_init)(void);
typedef int        (*PFN_onig_new)(void **reg, const unsigned char *pat, const unsigned char *pat_end,
                                   unsigned int opt, void *enc, void *syntax, void *einfo);
typedef ptrdiff_t  (*PFN_onig_search)(void *reg, const unsigned char *str, const unsigned char *end,
                                      const unsigned char *start, const unsigned char *range,
                                      OnigRegion *region, unsigned int opt);
typedef void       (*PFN_onig_free)(void *reg);
typedef OnigRegion *(*PFN_onig_region_new)(void);
typedef void       (*PFN_onig_region_free)(OnigRegion *region, int free_self);

/* -------------------------------------------------------------------------
 * bregonig.dll (K.Takata 64-bit BREGEXP/Onigmo API)
 * ------------------------------------------------------------------------- */
typedef struct BREGEXPW {
    const wchar_t  *outp;
    const wchar_t  *outendp;
    const int       splitctr;
    const wchar_t **splitp;
    int             rsv1;
    wchar_t        *parap;
    wchar_t        *paraendp;
    wchar_t        *transtblp;
    wchar_t       **startp;
    wchar_t       **endp;
    int             nparens;
} BREGEXPW;

typedef int  (*PFN_BMatchW)(const wchar_t *str, const wchar_t *target, const wchar_t *targetendp,
                            BREGEXPW **rxp, wchar_t *msg);
typedef void (*PFN_BRegfreeW)(BREGEXPW *rx);

/* -------------------------------------------------------------------------
 * C/Migemo API (64-bit migemo.dll)
 * ------------------------------------------------------------------------- */
typedef void          *(*PFN_migemo_open)(const char *dict);
typedef void           (*PFN_migemo_close)(void *obj);
typedef unsigned char *(*PFN_migemo_query)(void *obj, const unsigned char *query);
typedef void           (*PFN_migemo_release)(void *obj, unsigned char *str);
typedef int            (*PFN_migemo_is_enable)(void *obj);

/* -------------------------------------------------------------------------
 * Global dynamic module state
 * ------------------------------------------------------------------------- */
enum {
    RX_NONE = 0,
    RX_ONIGMO = 1,
    RX_BREGONIG = 2
};

static int     g_rx_mode = RX_NONE;
static HMODULE g_h_rx = NULL;

/* onigmo */
static PFN_onig_init        g_onig_init = NULL;
static PFN_onig_new         g_onig_new = NULL;
static PFN_onig_search      g_onig_search = NULL;
static PFN_onig_free        g_onig_free = NULL;
static PFN_onig_region_new  g_onig_region_new = NULL;
static PFN_onig_region_free g_onig_region_free = NULL;
static void                *g_onig_enc_utf16le = NULL;
static void                *g_onig_syntax = NULL;

/* bregonig */
static PFN_BMatchW   g_bmatch_w = NULL;
static PFN_BRegfreeW g_bregfree_w = NULL;

/* migemo */
static HMODULE              g_h_migemo = NULL;
static PFN_migemo_open      g_migemo_open = NULL;
static PFN_migemo_close     g_migemo_close = NULL;
static PFN_migemo_query     g_migemo_query = NULL;
static PFN_migemo_release   g_migemo_release = NULL;
static PFN_migemo_is_enable g_migemo_is_enable = NULL;
static void                *g_migemo_obj = NULL;
static int                  g_migemo_cp932 = 0;

struct ExtRegex {
    int       mode;
    void     *onig_reg;
    wchar_t  *breg_pat;
    BREGEXPW *breg_rx;
};

static HMODULE try_load_dll_in_dirs(const wchar_t *dll_name, const wchar_t *dirs[], int n_dirs,
                                    wchar_t *out_dir, size_t out_cap)
{
    int i;
    wchar_t full[MAX_PATH * 2];
    for (i = 0; i < n_dirs; i++) {
        if (!dirs[i] || !dirs[i][0]) continue;
        _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", dirs[i], dll_name);
        full[MAX_PATH * 2 - 1] = L'\0';
        if (GetFileAttributesW(full) != INVALID_FILE_ATTRIBUTES) {
            HMODULE h = LoadLibraryW(full);
            if (h) {
                if (out_dir && out_cap > 0) {
                    wcsncpy(out_dir, dirs[i], out_cap - 1);
                    out_dir[out_cap - 1] = L'\0';
                }
                return h;
            }
        }
    }
    return NULL;
}

static int try_open_migemo_dict(const wchar_t *base_dir)
{
    static const wchar_t *rels[] = {
        L"dict\\utf-8\\migemo-dict",
        L"dict\\migemo-dict",
        L"migemo-dict",
        L"dict\\cp932\\migemo-dict"
    };
    int i;
    wchar_t wpath[MAX_PATH * 2];
    char apath[MAX_PATH * 3];

    if (!base_dir || !base_dir[0] || !g_migemo_open) return 0;
    for (i = 0; i < 4; i++) {
        _snwprintf(wpath, MAX_PATH * 2 - 1, L"%ls\\%ls", base_dir, rels[i]);
        wpath[MAX_PATH * 2 - 1] = L'\0';
        if (GetFileAttributesW(wpath) == INVALID_FILE_ATTRIBUTES) continue;
        apath[0] = '\0';
        WideCharToMultiByte(CP_ACP, 0, wpath, -1, apath, (int)sizeof(apath), NULL, NULL);
        if (!apath[0]) continue;
        g_migemo_obj = g_migemo_open(apath);
        if (g_migemo_obj && (!g_migemo_is_enable || g_migemo_is_enable(g_migemo_obj))) {
            g_migemo_cp932 = (wcsstr(rels[i], L"cp932") != NULL) ? 1 : 0;
            return 1;
        }
        if (g_migemo_obj) {
            g_migemo_close(g_migemo_obj);
            g_migemo_obj = NULL;
        }
    }
    return 0;
}

void ext_search_shutdown(void)
{
    if (g_migemo_obj && g_migemo_close) {
        g_migemo_close(g_migemo_obj);
    }
    g_migemo_obj = NULL;
    if (g_h_migemo) {
        FreeLibrary(g_h_migemo);
        g_h_migemo = NULL;
    }
    g_migemo_open = NULL;
    g_migemo_close = NULL;
    g_migemo_query = NULL;
    g_migemo_release = NULL;
    g_migemo_is_enable = NULL;
    g_migemo_cp932 = 0;

    if (g_h_rx) {
        FreeLibrary(g_h_rx);
        g_h_rx = NULL;
    }
    g_rx_mode = RX_NONE;
    g_onig_init = NULL;
    g_onig_new = NULL;
    g_onig_search = NULL;
    g_onig_free = NULL;
    g_onig_region_new = NULL;
    g_onig_region_free = NULL;
    g_onig_enc_utf16le = NULL;
    g_onig_syntax = NULL;
    g_bmatch_w = NULL;
    g_bregfree_w = NULL;
}

void ext_search_init(const wchar_t *exe_dir, const wchar_t *extra_dir)
{
    wchar_t sub_dll[MAX_PATH * 2];
    const wchar_t *dirs[3];
    int n_dirs = 0;
    wchar_t found_dir[MAX_PATH * 2];

    ext_search_shutdown();

    sub_dll[0] = L'\0';
    if (exe_dir && exe_dir[0]) {
        dirs[n_dirs++] = exe_dir;
        _snwprintf(sub_dll, MAX_PATH * 2 - 1, L"%ls\\dll", exe_dir);
        sub_dll[MAX_PATH * 2 - 1] = L'\0';
        dirs[n_dirs++] = sub_dll;
    }
    if (extra_dir && extra_dir[0]) {
        dirs[n_dirs++] = extra_dir;
    }

    /* 1. Regex backend: prefer onigmo.dll, fallback to bregonig.dll */
    found_dir[0] = L'\0';
    g_h_rx = try_load_dll_in_dirs(L"onigmo.dll", dirs, n_dirs, found_dir, MAX_PATH * 2);
    if (g_h_rx) {
        g_onig_init        = (PFN_onig_init)GetProcAddress(g_h_rx, "onig_init");
        g_onig_new         = (PFN_onig_new)GetProcAddress(g_h_rx, "onig_new");
        g_onig_search      = (PFN_onig_search)GetProcAddress(g_h_rx, "onig_search");
        g_onig_free        = (PFN_onig_free)GetProcAddress(g_h_rx, "onig_free");
        g_onig_region_new  = (PFN_onig_region_new)GetProcAddress(g_h_rx, "onig_region_new");
        g_onig_region_free = (PFN_onig_region_free)GetProcAddress(g_h_rx, "onig_region_free");
        g_onig_enc_utf16le = (void *)GetProcAddress(g_h_rx, "OnigEncodingUTF16_LE");
        g_onig_syntax      = (void *)GetProcAddress(g_h_rx, "OnigSyntaxDefault");
        if (!g_onig_syntax)
            g_onig_syntax  = (void *)GetProcAddress(g_h_rx, "OnigSyntaxPerl");
        if (!g_onig_syntax)
            g_onig_syntax  = (void *)GetProcAddress(g_h_rx, "OnigSyntaxRuby");

        if (g_onig_new && g_onig_search && g_onig_free && g_onig_region_new &&
            g_onig_region_free && g_onig_enc_utf16le && g_onig_syntax) {
            if (g_onig_init) g_onig_init();
            g_rx_mode = RX_ONIGMO;
        } else {
            FreeLibrary(g_h_rx);
            g_h_rx = NULL;
        }
    }

    if (g_rx_mode == RX_NONE) {
        g_h_rx = try_load_dll_in_dirs(L"bregonig.dll", dirs, n_dirs, found_dir, MAX_PATH * 2);
        if (g_h_rx) {
            g_bmatch_w   = (PFN_BMatchW)GetProcAddress(g_h_rx, "BMatchW");
            g_bregfree_w = (PFN_BRegfreeW)GetProcAddress(g_h_rx, "BRegfreeW");
            if (g_bmatch_w && g_bregfree_w) {
                g_rx_mode = RX_BREGONIG;
            } else {
                FreeLibrary(g_h_rx);
                g_h_rx = NULL;
            }
        }
    }

    /* 2. C/Migemo (migemo.dll) */
    found_dir[0] = L'\0';
    g_h_migemo = try_load_dll_in_dirs(L"migemo.dll", dirs, n_dirs, found_dir, MAX_PATH * 2);
    if (g_h_migemo) {
        g_migemo_open      = (PFN_migemo_open)GetProcAddress(g_h_migemo, "migemo_open");
        g_migemo_close     = (PFN_migemo_close)GetProcAddress(g_h_migemo, "migemo_close");
        g_migemo_query     = (PFN_migemo_query)GetProcAddress(g_h_migemo, "migemo_query");
        g_migemo_release   = (PFN_migemo_release)GetProcAddress(g_h_migemo, "migemo_release");
        g_migemo_is_enable = (PFN_migemo_is_enable)GetProcAddress(g_h_migemo, "migemo_is_enable");

        if (g_migemo_open && g_migemo_close && g_migemo_query && g_migemo_release) {
            int ok = try_open_migemo_dict(found_dir);
            if (!ok && extra_dir && extra_dir[0]) ok = try_open_migemo_dict(extra_dir);
            if (!ok && exe_dir && exe_dir[0])     ok = try_open_migemo_dict(exe_dir);
            if (!ok) {
                FreeLibrary(g_h_migemo);
                g_h_migemo = NULL;
            }
        } else {
            FreeLibrary(g_h_migemo);
            g_h_migemo = NULL;
        }
    }
}

const wchar_t *ext_regex_backend_name(void)
{
    if (g_rx_mode == RX_ONIGMO)   return L"onigmo.dll";
    if (g_rx_mode == RX_BREGONIG) return L"bregonig.dll";
    return NULL;
}

int ext_migemo_is_ready(void)
{
    return (g_migemo_obj != NULL && g_rx_mode != RX_NONE) ? 1 : 0;
}

ExtRegex *ext_regex_compile(const wchar_t *pattern, int case_sensitive)
{
    ExtRegex *rx;
    size_t plen;
    if (!pattern || !pattern[0] || g_rx_mode == RX_NONE) return NULL;
    plen = wcslen(pattern);

    rx = (ExtRegex *)calloc(1, sizeof(ExtRegex));
    if (!rx) return NULL;
    rx->mode = g_rx_mode;

    if (g_rx_mode == RX_ONIGMO) {
        unsigned int opt = case_sensitive ? 0u : 1u; /* ONIG_OPTION_IGNORECASE == 1 */
        const unsigned char *p = (const unsigned char *)pattern;
        const unsigned char *pe = p + plen * sizeof(wchar_t);
        int r = g_onig_new(&rx->onig_reg, p, pe, opt, g_onig_enc_utf16le, g_onig_syntax, NULL);
        if (r != 0 || !rx->onig_reg) {
            free(rx);
            return NULL;
        }
        return rx;
    }

    if (g_rx_mode == RX_BREGONIG) {
        /* Build m\x01<pattern>\x01k or m\x01<pattern>\x01ik */
        wchar_t *buf = (wchar_t *)malloc((plen + 10) * sizeof(wchar_t));
        wchar_t msg[256];
        const wchar_t dummy[2] = L" ";
        int r;
        if (!buf) {
            free(rx);
            return NULL;
        }
        buf[0] = L'm';
        buf[1] = 0x0001;
        memcpy(buf + 2, pattern, plen * sizeof(wchar_t));
        buf[2 + plen] = 0x0001;
        if (case_sensitive) {
            buf[3 + plen] = L'k';
            buf[4 + plen] = L'\0';
        } else {
            buf[3 + plen] = L'i';
            buf[4 + plen] = L'k';
            buf[5 + plen] = L'\0';
        }
        msg[0] = L'\0';
        r = g_bmatch_w(buf, dummy, dummy + 1, &rx->breg_rx, msg);
        if (r < 0 || !rx->breg_rx) {
            if (rx->breg_rx) g_bregfree_w(rx->breg_rx);
            free(buf);
            free(rx);
            return NULL;
        }
        rx->breg_pat = buf;
        return rx;
    }

    free(rx);
    return NULL;
}

int ext_regex_search(ExtRegex *rx, const wchar_t *text, size_t len,
                     size_t *out_start, size_t *out_len)
{
    if (!rx || !text) return 0;

    if (rx->mode == RX_ONIGMO && rx->onig_reg) {
        OnigRegion *reg = g_onig_region_new();
        const unsigned char *s = (const unsigned char *)text;
        const unsigned char *e = s + len * sizeof(wchar_t);
        ptrdiff_t pos;
        if (!reg) return 0;
        pos = g_onig_search(rx->onig_reg, s, e, s, e, reg, 0u);
        if (pos >= 0 && reg->num_regs > 0 && reg->beg && reg->end) {
            if (out_start) *out_start = (size_t)(reg->beg[0] / (ptrdiff_t)sizeof(wchar_t));
            if (out_len)   *out_len   = (size_t)((reg->end[0] - reg->beg[0]) / (ptrdiff_t)sizeof(wchar_t));
            g_onig_region_free(reg, 1);
            return 1;
        }
        g_onig_region_free(reg, 1);
        return 0;
    }

    if (rx->mode == RX_BREGONIG && rx->breg_rx) {
        wchar_t msg[256];
        int r = g_bmatch_w(NULL, text, text + len, &rx->breg_rx, msg);
        if (r > 0 && rx->breg_rx && rx->breg_rx->startp && rx->breg_rx->endp &&
            rx->breg_rx->startp[0] >= text && rx->breg_rx->endp[0] >= rx->breg_rx->startp[0]) {
            if (out_start) *out_start = (size_t)(rx->breg_rx->startp[0] - text);
            if (out_len)   *out_len   = (size_t)(rx->breg_rx->endp[0] - rx->breg_rx->startp[0]);
            return 1;
        }
        return 0;
    }

    return 0;
}

void ext_regex_free(ExtRegex *rx)
{
    if (!rx) return;
    if (rx->mode == RX_ONIGMO && rx->onig_reg && g_onig_free)
        g_onig_free(rx->onig_reg);
    if (rx->mode == RX_BREGONIG) {
        if (rx->breg_rx && g_bregfree_w) g_bregfree_w(rx->breg_rx);
        free(rx->breg_pat);
    }
    free(rx);
}

wchar_t *ext_migemo_query_w(const wchar_t *ascii_query)
{
    char qbuf[512];
    unsigned char *res;
    UINT cp;
    int wlen;
    wchar_t *wout;

    if (!g_migemo_obj || !g_migemo_query || !g_migemo_release || !ascii_query || !ascii_query[0])
        return NULL;

    qbuf[0] = '\0';
    WideCharToMultiByte(g_migemo_cp932 ? 932 : CP_UTF8, 0, ascii_query, -1, qbuf, (int)sizeof(qbuf), NULL, NULL);
    if (!qbuf[0]) return NULL;

    res = g_migemo_query(g_migemo_obj, (const unsigned char *)qbuf);
    if (!res) return NULL;

    cp = g_migemo_cp932 ? 932 : CP_UTF8;
    wlen = MultiByteToWideChar(cp, (cp == CP_UTF8) ? MB_ERR_INVALID_CHARS : 0, (const char *)res, -1, NULL, 0);
    if (wlen <= 0 && cp == CP_UTF8) {
        cp = 932;
        wlen = MultiByteToWideChar(cp, 0, (const char *)res, -1, NULL, 0);
    }
    if (wlen <= 0) {
        g_migemo_release(g_migemo_obj, res);
        return NULL;
    }

    wout = (wchar_t *)malloc((size_t)wlen * sizeof(wchar_t));
    if (wout) {
        MultiByteToWideChar(cp, 0, (const char *)res, -1, wout, wlen);
    }
    g_migemo_release(g_migemo_obj, res);
    return wout;
}

static int is_pure_ascii_token(const wchar_t *s)
{
    size_t i;
    if (!s || !s[0]) return 0;
    for (i = 0; s[i]; i++) {
        if (s[i] > 0x7F) return 0;
    }
    return 1;
}

int ext_grep_store(const CsStore *st, const wchar_t *query,
                   int case_sensitive, int use_regex, int use_migemo,
                   CsGrepHit *out, int max_out, int *out_total)
{
    wchar_t *mig_pat = NULL;
    const wchar_t *pat = query;
    ExtRegex *rx;
    int pi, cnt = 0, total = 0;

    if (out_total) *out_total = 0;
    if (!st || !query || !query[0] || !out || max_out <= 0) return 0;

    if (use_migemo && ext_migemo_is_ready() && is_pure_ascii_token(query)) {
        mig_pat = ext_migemo_query_w(query);
        if (mig_pat && mig_pat[0]) {
            pat = mig_pat;
            use_regex = 1;
            case_sensitive = 0;
        }
    }

    if (!use_regex) {
        free(mig_pat);
        return cs_store_grep(st, query, case_sensitive, out, max_out, out_total);
    }

    rx = ext_regex_compile(pat, case_sensitive);
    free(mig_pat);
    if (!rx) return 0;

    for (pi = 0; pi < st->count; pi++) {
        const wchar_t *b = st->pages[pi].body;
        const wchar_t *p;
        int line_no = 1;
        if (!b) continue;
        p = b;
        while (*p) {
            const wchar_t *le = p;
            size_t llen, ms = 0, mlen = 0;
            while (*le && *le != L'\r' && *le != L'\n') le++;
            llen = (size_t)(le - p);
            if (llen > 0 && ext_regex_search(rx, p, llen, &ms, &mlen)) {
                total++;
                if (cnt < max_out) {
                    CsGrepHit *h = &out[cnt++];
                    size_t copy_len = llen < 179 ? llen : 179;
                    h->page_idx = pi;
                    h->line_no = line_no;
                    h->char_offset = (size_t)(p - b) + ms;
                    h->match_len = mlen > 0 ? mlen : 1;
                    memcpy(h->line_text, p, copy_len * sizeof(wchar_t));
                    h->line_text[copy_len] = L'\0';
                }
            }
            p = le;
            if (*p == L'\r') p++;
            if (*p == L'\n') p++;
            line_no++;
        }
    }

    ext_regex_free(rx);
    if (out_total) *out_total = total;
    return cnt;
}

int ext_page_matches_migemo(const CsPage *p, const wchar_t *query)
{
    wchar_t qbuf[256];
    wchar_t *tok, *ctx = NULL;
    if (!p || !query || !query[0]) return 1;
    if (!ext_migemo_is_ready()) return 0;

    wcsncpy(qbuf, query, 255);
    qbuf[255] = L'\0';
    for (tok = wcstok(qbuf, L" \t\u3000", &ctx); tok; tok = wcstok(NULL, L" \t\u3000", &ctx)) {
        wchar_t *pat = NULL;
        ExtRegex *rx = NULL;
        int hit = 0;
        if (is_pure_ascii_token(tok) && wcslen(tok) >= 2) {
            pat = ext_migemo_query_w(tok);
        }
        if (pat && pat[0]) {
            rx = ext_regex_compile(pat, 0);
            free(pat);
        }
        if (rx) {
            if (ext_regex_search(rx, p->title, wcslen(p->title), NULL, NULL))
                hit = 1;
            else if (p->body && ext_regex_search(rx, p->body, p->body_len, NULL, NULL))
                hit = 1;
            ext_regex_free(rx);
        } else {
            /* Plain case-insensitive substring */
            size_t tlen = wcslen(tok);
            const wchar_t *hay[2] = { p->title, p->body };
            int hi;
            for (hi = 0; hi < 2 && !hit; hi++) {
                const wchar_t *s = hay[hi];
                if (!s) continue;
                while (*s) {
                    if (_wcsnicmp(s, tok, tlen) == 0) { hit = 1; break; }
                    s++;
                }
            }
        }
        if (!hit) return 0;
    }
    return 1;
}
