#define COBJMACROS
#include "store.h"
#include "vault.h"
#include "susie_img.h"
#include <wincodec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <time.h>
#include <math.h>

/* -------------------------------------------------------------------------
 * UTF-8 <-> UTF-16 helpers
 * ------------------------------------------------------------------------- */
static wchar_t *utf8_to_wide(const char *s, int slen)
{
    int need;
    wchar_t *w;
    if (!s || slen == 0) {
        w = (wchar_t *)calloc(1, sizeof(wchar_t));
        return w;
    }
    need = MultiByteToWideChar(CP_UTF8, 0, s, slen, NULL, 0);
    if (need <= 0) {
        w = (wchar_t *)calloc(1, sizeof(wchar_t));
        return w;
    }
    w = (wchar_t *)malloc((size_t)(need + 1) * sizeof(wchar_t));
    if (!w) return NULL;
    MultiByteToWideChar(CP_UTF8, 0, s, slen, w, need);
    w[need] = L'\0';
    return w;
}

wchar_t *cs_decode_text_auto(const char *raw, size_t len)
{
    const unsigned char *u = (const unsigned char *)raw;
    int need;
    wchar_t *w;

    if (!raw || len == 0)
        return (wchar_t *)calloc(1, sizeof(wchar_t));

    /* 1. UTF-16 LE BOM (FF FE) */
    if (len >= 2 && u[0] == 0xFF && u[1] == 0xFE) {
        size_t wcnt = (len - 2) / 2;
        w = (wchar_t *)malloc((wcnt + 1) * sizeof(wchar_t));
        if (!w) return NULL;
        if (wcnt > 0) memcpy(w, raw + 2, wcnt * sizeof(wchar_t));
        w[wcnt] = L'\0';
        return w;
    }
    /* 2. UTF-16 BE BOM (FE FF) */
    if (len >= 2 && u[0] == 0xFE && u[1] == 0xFF) {
        size_t wcnt = (len - 2) / 2, i;
        w = (wchar_t *)malloc((wcnt + 1) * sizeof(wchar_t));
        if (!w) return NULL;
        for (i = 0; i < wcnt; i++) {
            unsigned char hi = u[2 + i * 2];
            unsigned char lo = u[2 + i * 2 + 1];
            w[i] = (wchar_t)(((unsigned int)hi << 8) | lo);
        }
        w[wcnt] = L'\0';
        return w;
    }
    /* 3. UTF-8 BOM (EF BB BF) */
    if (len >= 3 && u[0] == 0xEF && u[1] == 0xBB && u[2] == 0xBF) {
        return utf8_to_wide(raw + 3, (int)(len - 3));
    }

    /* 4. Strict UTF-8 validation (MB_ERR_INVALID_CHARS) */
    need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, raw, (int)len, NULL, 0);
    if (need > 0) {
        w = (wchar_t *)malloc((size_t)(need + 1) * sizeof(wchar_t));
        if (!w) return NULL;
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, raw, (int)len, w, need);
        w[need] = L'\0';
        return w;
    }

    /* 5. Shift-JIS (CP932) fallback */
    need = MultiByteToWideChar(932, 0, raw, (int)len, NULL, 0);
    if (need > 0) {
        w = (wchar_t *)malloc((size_t)(need + 1) * sizeof(wchar_t));
        if (!w) return NULL;
        MultiByteToWideChar(932, 0, raw, (int)len, w, need);
        w[need] = L'\0';
        return w;
    }

    /* 6. Last resort: ACP / lossy UTF-8 */
    return utf8_to_wide(raw, (int)len);
}

static char *wide_to_utf8(const wchar_t *w, int *out_len)
{
    int need;
    char *s;
    if (out_len) *out_len = 0;
    if (!w || !w[0]) {
        s = (char *)calloc(1, 1);
        return s;
    }
    need = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    if (need <= 0) return NULL;
    s = (char *)malloc((size_t)need);
    if (!s) return NULL;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s, need, NULL, NULL);
    if (out_len) *out_len = need - 1;
    return s;
}

static int64_t filetime_to_unix(const FILETIME *ft)
{
    ULARGE_INTEGER ui;
    ui.LowPart = ft->dwLowDateTime;
    ui.HighPart = ft->dwHighDateTime;
    if (ui.QuadPart < 116444736000000000ULL) return 0;
    return (int64_t)((ui.QuadPart - 116444736000000000ULL) / 10000000ULL);
}

static void normalize_crlf(const wchar_t *src, wchar_t **out_buf, size_t *out_len)
{
    size_t slen = src ? wcslen(src) : 0;
    wchar_t *dst = (wchar_t *)malloc((slen * 2 + 2) * sizeof(wchar_t));
    size_t i, o = 0;
    if (!dst) {
        *out_buf = NULL;
        *out_len = 0;
        return;
    }
    for (i = 0; i < slen; i++) {
        if (src[i] == L'\r') {
            if (i + 1 < slen && src[i + 1] == L'\n') i++;
            dst[o++] = L'\r';
            dst[o++] = L'\n';
        } else if (src[i] == L'\n') {
            dst[o++] = L'\r';
            dst[o++] = L'\n';
        } else {
            dst[o++] = src[i];
        }
    }
    dst[o] = L'\0';
    *out_buf = dst;
    *out_len = o;
}

static const wchar_t *ext_str_from_mode(int ext_mode)
{
    if (ext_mode == CS_EXT_SB)  return L".sb";
    if (ext_mode == CS_EXT_TXT) return L".txt";
    return L".md";
}

static void title_to_safe_filename(const wchar_t *title, const wchar_t *ext, wchar_t *out, size_t cap)
{
    size_t i = 0, o = 0;
    if (!ext || !ext[0]) ext = L".md";
    if (!title || !title[0]) {
        _snwprintf(out, cap - 1, L"Untitled%ls", ext);
        out[cap - 1] = L'\0';
        return;
    }
    while (title[i] && o + 8 < cap) {
        wchar_t c = title[i++];
        if (c < 0x20 || c == L'\\' || c == L'/' || c == L':' || c == L'*' ||
            c == L'?' || c == L'"' || c == L'<' || c == L'>' || c == L'|') {
            out[o++] = L'_';
        } else {
            out[o++] = c;
        }
    }
    while (o > 0 && (out[o - 1] == L' ' || out[o - 1] == L'.'))
        o--;
    if (o == 0) {
        wcsncpy(out, L"Untitled", cap - 6);
        o = wcslen(out);
    }
    out[o] = L'\0';
    wcscat(out, ext);
}

static int is_image_token(const wchar_t *tok)
{
    size_t len = wcslen(tok);
    if (len < 5) return 0;
    if (_wcsnicmp(tok, L"./image/", 8) == 0 || _wcsnicmp(tok, L"image/", 6) == 0 ||
        _wcsnicmp(tok, L"./_assets/", 10) == 0 || _wcsnicmp(tok, L"_assets/", 8) == 0)
        return 1;
    if (len >= 4) {
        const wchar_t *ext = wcsrchr(tok, L'.');
        if (ext && (_wcsicmp(ext, L".png") == 0 || _wcsicmp(ext, L".jpg") == 0 ||
                    _wcsicmp(ext, L".jpeg") == 0 || _wcsicmp(ext, L".webp") == 0 ||
                    _wcsicmp(ext, L".bmp") == 0 || _wcsicmp(ext, L".gif") == 0 ||
                    _wcsicmp(ext, L".tif") == 0 || _wcsicmp(ext, L".tiff") == 0 ||
                    susie_is_ext_supported(ext)))
            return 1;
    }
    return 0;
}

static int is_url_token(const wchar_t *tok)
{
    return (_wcsnicmp(tok, L"http://", 7) == 0 || _wcsnicmp(tok, L"https://", 8) == 0);
}

static void page_free_links(CsPage *p)
{
    int i;
    for (i = 0; i < p->link_cnt; i++)
        free(p->links[i]);
    free(p->links);
    p->links = NULL;
    p->link_cnt = 0;
    p->link_cap = 0;
}

static void page_add_link(CsPage *p, const wchar_t *link)
{
    int i;
    wchar_t clean[CS_MAX_TITLE];
    size_t len;
    if (!link || !link[0]) return;
    while (*link == L' ' || *link == L'\t') link++;
    wcsncpy(clean, link, CS_MAX_TITLE - 1);
    clean[CS_MAX_TITLE - 1] = L'\0';
    len = wcslen(clean);
    while (len > 0 && (clean[len - 1] == L' ' || clean[len - 1] == L'\t'))
        clean[--len] = L'\0';
    if (len == 0 || _wcsicmp(clean, p->title) == 0)
        return;
    if (is_url_token(clean) || is_image_token(clean))
        return;
    for (i = 0; i < p->link_cnt; i++) {
        if (_wcsicmp(p->links[i], clean) == 0)
            return;
    }
    if (p->link_cnt >= CS_MAX_LINKS) return;
    if (p->link_cnt >= p->link_cap) {
        int ncap = p->link_cap ? p->link_cap * 2 : 16;
        wchar_t **nl = (wchar_t **)realloc(p->links, (size_t)ncap * sizeof(wchar_t *));
        if (!nl) return;
        p->links = nl;
        p->link_cap = ncap;
    }
    p->links[p->link_cnt] = _wcsdup(clean);
    if (p->links[p->link_cnt]) p->link_cnt++;
}

/* Parse page title (line 1), snippet, first local thumbnail, and all [links] / [[links]] / #tags */
static void page_parse_content(CsPage *p)
{
    const wchar_t *s = p->body ? p->body : L"";
    const wchar_t *line_start = s;
    int line_no = 0;
    int in_code = 0;
    int in_fence = 0;
    int code_indent = 0;
    size_t snip_pos = 0;

    page_free_links(p);
    p->snippet[0] = L'\0';
    p->thumb_rel[0] = L'\0';

    while (*line_start) {
        const wchar_t *eol = line_start;
        size_t llen;
        int indent = 0;
        const wchar_t *t;

        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
        llen = (size_t)(eol - line_start);

        if (line_no == 0) {
            /* Line 1 is the page title (strip leading Markdown "# " if present) */
            const wchar_t *ts = line_start;
            size_t tlen;
            while (ts < eol && *ts == L'#') ts++;
            if (ts > line_start && ts < eol && (*ts == L' ' || *ts == L'\t')) {
                while (ts < eol && (*ts == L' ' || *ts == L'\t')) ts++;
            } else {
                ts = line_start;
            }
            llen = (size_t)(eol - ts);
            tlen = (llen < CS_MAX_TITLE - 1) ? llen : (CS_MAX_TITLE - 1);
            memcpy(p->title, ts, tlen * sizeof(wchar_t));
            p->title[tlen] = L'\0';
            while (tlen > 0 && (p->title[tlen - 1] == L' ' || p->title[tlen - 1] == L'\t'))
                p->title[--tlen] = L'\0';
            if (!p->title[0]) wcscpy(p->title, L"Untitled");
        } else {
            /* Measure indentation */
            t = line_start;
            while (t < eol && (*t == L' ' || *t == L'\t')) {
                indent++;
                t++;
            }
            if ((size_t)(eol - t) >= 3 && t[0] == L'`' && t[1] == L'`' && t[2] == L'`') {
                in_fence = !in_fence;
            } else if (!in_fence) {
                if (in_code && t < eol && indent <= code_indent)
                    in_code = 0;
                if (!in_code && (size_t)(eol - t) >= 5 && _wcsnicmp(t, L"code:", 5) == 0) {
                    in_code = 1;
                    code_indent = indent;
                } else if (!in_code) {
                    /* Build card snippet from non-empty body lines */
                    if (t < eol && snip_pos + 2 < CS_MAX_SNIPPET) {
                        const wchar_t *q = t;
                        if (snip_pos > 0) p->snippet[snip_pos++] = L' ';
                        while (q < eol && snip_pos + 1 < CS_MAX_SNIPPET) {
                            p->snippet[snip_pos++] = *q++;
                        }
                        p->snippet[snip_pos] = L'\0';
                    }

                    /* Scan for ![alt](img), [[wikilink]], [cosense link], [./_assets/...], and #tags */
                    {
                        const wchar_t *q = t;
                        while (q < eol) {
                            /* Markdown image ![alt](path) */
                            if (*q == L'!' && q + 1 < eol && q[1] == L'[') {
                                const wchar_t *cb = q + 2;
                                while (cb < eol && *cb != L']') cb++;
                                if (cb + 2 < eol && cb[1] == L'(') {
                                    const wchar_t *cp = cb + 2;
                                    while (cp < eol && *cp != L')') cp++;
                                    if (cp < eol && cp > cb + 2) {
                                        size_t plen = (size_t)(cp - (cb + 2));
                                        wchar_t imgp[MAX_PATH];
                                        size_t clen = (plen < MAX_PATH - 1) ? plen : (MAX_PATH - 1);
                                        memcpy(imgp, cb + 2, clen * sizeof(wchar_t));
                                        imgp[clen] = L'\0';
                                        if (is_image_token(imgp) && !p->thumb_rel[0]) {
                                            const wchar_t *rel = imgp;
                                            if (wcsncmp(rel, L"./", 2) == 0) rel += 2;
                                            wcsncpy(p->thumb_rel, rel, MAX_PATH - 1);
                                            p->thumb_rel[MAX_PATH - 1] = L'\0';
                                        }
                                        q = cp + 1;
                                        continue;
                                    }
                                }
                            }
                            /* Markdown WikiLink [[Title]], [[folder/Title#Heading|Alias]] */
                            if (*q == L'[' && q + 1 < eol && q[1] == L'[') {
                                const wchar_t *close = q + 2;
                                while (close + 1 < eol && !(close[0] == L']' && close[1] == L']')) close++;
                                if (close + 1 < eol && close > q + 2) {
                                    const wchar_t *start = q + 2;
                                    const wchar_t *bar = start;
                                    const wchar_t *sl;
                                    size_t blen;
                                    wchar_t inner[CS_MAX_TITLE];
                                    size_t clen;
                                    while (bar < close && *bar != L'|' && *bar != L'#') bar++;
                                    for (sl = bar; sl > start; sl--) {
                                        if (sl[-1] == L'/' || sl[-1] == L'\\') {
                                            start = sl;
                                            break;
                                        }
                                    }
                                    blen = (size_t)(bar - start);
                                    clen = (blen < CS_MAX_TITLE - 1) ? blen : (CS_MAX_TITLE - 1);
                                    memcpy(inner, start, clen * sizeof(wchar_t));
                                    inner[clen] = L'\0';
                                    if (clen > 0) page_add_link(p, inner);
                                    q = close + 2;
                                    continue;
                                }
                            }
                            /* Cosense [Link] or Markdown [label](url) */
                            if (*q == L'[') {
                                const wchar_t *close = q + 1;
                                while (close < eol && *close != L']') close++;
                                if (close < eol && close > q + 1) {
                                    /* Skip Markdown [label](url) */
                                    if (close + 1 < eol && close[1] == L'(') {
                                        const wchar_t *cp = close + 2;
                                        while (cp < eol && *cp != L')') cp++;
                                        if (cp < eol) {
                                            q = cp + 1;
                                            continue;
                                        }
                                    }
                                    /* Skip howm reminder token [YYYY-MM-DD](@|!|+|-|~|.) */
                                    if (close - (q + 1) == 10 && close + 1 < eol &&
                                        q[5] == L'-' && q[8] == L'-' &&
                                        (close[1] == L'@' || close[1] == L'!' || close[1] == L'+' ||
                                         close[1] == L'-' || close[1] == L'~' || close[1] == L'.')) {
                                        q = close + 2;
                                        continue;
                                    }
                                    {
                                        size_t blen = (size_t)(close - (q + 1));
                                        wchar_t inner[CS_MAX_TITLE];
                                        size_t clen = (blen < CS_MAX_TITLE - 1) ? blen : (CS_MAX_TITLE - 1);
                                        memcpy(inner, q + 1, clen * sizeof(wchar_t));
                                        inner[clen] = L'\0';

                                        /* Skip Markdown task checkbox [ ] / [x] and Cosense decoration [* bold] */
                                        if ((clen == 1 && (inner[0] == L' ' || inner[0] == L'x' || inner[0] == L'X')) ||
                                            ((inner[0] == L'*' || inner[0] == L'/' || inner[0] == L'-' || inner[0] == L'_') &&
                                             wcschr(inner, L' ') != NULL)) {
                                            /* Not a link */
                                        } else if (is_image_token(inner)) {
                                            if (!p->thumb_rel[0]) {
                                                const wchar_t *rel = inner;
                                                if (wcsncmp(rel, L"./", 2) == 0) rel += 2;
                                                wcsncpy(p->thumb_rel, rel, MAX_PATH - 1);
                                                p->thumb_rel[MAX_PATH - 1] = L'\0';
                                            }
                                        } else if (!is_url_token(inner)) {
                                            if (!wcsstr(inner, L"http://") && !wcsstr(inner, L"https://")) {
                                                page_add_link(p, inner);
                                            }
                                        }
                                    }
                                    q = close + 1;
                                    continue;
                                }
                            } else if (*q == L'#' && (q == t || q[-1] == L' ' || q[-1] == L'\t')) {
                                /* Ignore Markdown heading "# Heading" (space after #) */
                                if (q + 1 < eol && q[1] != L'#' && q[1] != L' ' && q[1] != L'\t') {
                                    const wchar_t *te = q + 1;
                                    while (te < eol && *te != L' ' && *te != L'\t' && *te != L'[' && *te != L']')
                                        te++;
                                    if (te > q + 1) {
                                        size_t tlen = (size_t)(te - (q + 1));
                                        wchar_t tag[CS_MAX_TITLE];
                                        size_t clen = (tlen < CS_MAX_TITLE - 1) ? tlen : (CS_MAX_TITLE - 1);
                                        memcpy(tag, q + 1, clen * sizeof(wchar_t));
                                        tag[clen] = L'\0';
                                        page_add_link(p, tag);
                                        q = te;
                                        continue;
                                    }
                                }
                            }
                            q++;
                        }
                    }
                }
            }
        }

        line_no++;
        if (*eol == L'\r' && eol[1] == L'\n') line_start = eol + 2;
        else if (*eol == L'\r' || *eol == L'\n') line_start = eol + 1;
        else break;
    }
}

static void save_pins_meta(const CsStore *st)
{
    FILE *fp = _wfopen(st->meta_path, L"wb");
    int i;
    if (!fp) return;
    fprintf(fp, "[pinned]\r\n");
    for (i = 0; i < st->count; i++) {
        if (st->pages[i].pinned) {
            int len = 0;
            char *u8 = wide_to_utf8(st->pages[i].title, &len);
            if (u8) {
                fprintf(fp, "%s=1\r\n", u8);
                free(u8);
            }
        }
    }
    fprintf(fp, "\r\n[accessed]\r\n");
    for (i = 0; i < st->count; i++) {
        if (st->pages[i].last_accessed > 0) {
            int len = 0;
            char *u8 = wide_to_utf8(st->pages[i].title, &len);
            if (u8) {
                fprintf(fp, "%s=%lld\r\n", u8, (long long)st->pages[i].last_accessed);
                free(u8);
            }
        }
    }
    fclose(fp);
}

static void load_pins_meta(CsStore *st)
{
    FILE *fp = _wfopen(st->meta_path, L"rb");
    char line[1024];
    int sec = 0; /* 0=pinned, 1=accessed */
    if (!fp) return;
    while (fgets(line, sizeof(line), fp)) {
        size_t l = strlen(line);
        while (l > 0 && (line[l - 1] == '\r' || line[l - 1] == '\n'))
            line[--l] = '\0';
        if (line[0] == '[') {
            if (_stricmp(line, "[accessed]") == 0) sec = 1;
            else if (_stricmp(line, "[pinned]") == 0) sec = 0;
            continue;
        }
        {
            char *eq = strchr(line, '=');
            if (!eq || eq == line) continue;
            *eq = '\0';
            {
                wchar_t *wtitle = utf8_to_wide(line, (int)strlen(line));
                if (wtitle) {
                    int idx = cs_store_find(st, wtitle);
                    if (idx >= 0) {
                        if (sec == 0) {
                            st->pages[idx].pinned = 1;
                        } else if (sec == 1) {
                            st->pages[idx].last_accessed = _strtoi64(eq + 1, NULL, 10);
                        }
                    }
                    free(wtitle);
                }
            }
        }
    }
    fclose(fp);
}

void cs_store_init(CsStore *st, const wchar_t *notes_dir)
{
    size_t len;
    memset(st, 0, sizeof(*st));
    wcsncpy(st->notes_dir, notes_dir, MAX_PATH * 2 - 32);
    st->notes_dir[MAX_PATH * 2 - 32] = L'\0';
    len = wcslen(st->notes_dir);
    while (len > 0 && (st->notes_dir[len - 1] == L'\\' || st->notes_dir[len - 1] == L'/'))
        st->notes_dir[--len] = L'\0';

    CreateDirectoryW(st->notes_dir, NULL);
    _snwprintf(st->assets_dir, MAX_PATH * 2 - 1, L"%ls\\image", st->notes_dir);
    st->assets_dir[MAX_PATH * 2 - 1] = L'\0';

    _snwprintf(st->meta_path, MAX_PATH * 2 - 1, L"%ls\\_meta.ini", st->notes_dir);
    st->meta_path[MAX_PATH * 2 - 1] = L'\0';
}

void cs_store_clear_pages(CsStore *st)
{
    int i;
    if (!st) return;
    for (i = 0; i < st->count; i++) {
        if (st->pages[i].body) {
            if (st->is_vault)
                SecureZeroMemory(st->pages[i].body, (st->pages[i].body_len + 1) * sizeof(wchar_t));
            free(st->pages[i].body);
        }
        page_free_links(&st->pages[i]);
    }
    st->count = 0;
}

void cs_store_free(CsStore *st)
{
    cs_store_clear_pages(st);
    free(st->pages);
    st->pages = NULL;
    st->cap = 0;
    SecureZeroMemory(st->vault_key, sizeof(st->vault_key));
    SecureZeroMemory(st->vault_salt, sizeof(st->vault_salt));
    st->is_vault = 0;
}

static int ensure_page_cap(CsStore *st)
{
    if (st->count < st->cap) return 1;
    {
        int ncap = st->cap ? st->cap * 2 : 64;
        CsPage *np = (CsPage *)realloc(st->pages, (size_t)ncap * sizeof(CsPage));
        if (!np) return 0;
        st->pages = np;
        st->cap = ncap;
        return 1;
    }
}

static int write_page_file(const CsStore *st, const CsPage *p)
{
    wchar_t full[MAX_PATH * 2];
    HANDLE h;
    char *u8;
    int u8len = 0;
    DWORD wr = 0;

    _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, p->filename);
    full[MAX_PATH * 2 - 1] = L'\0';

    u8 = wide_to_utf8(p->body ? p->body : L"", &u8len);
    if (!u8) return 0;

    h = CreateFileW(full, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        free(u8);
        return 0;
    }
    if (u8len > 0)
        WriteFile(h, u8, (DWORD)u8len, &wr, NULL);
    CloseHandle(h);
    free(u8);
    return 1;
}

void cs_store_rebuild_backlinks(CsStore *st)
{
    int i, j;
    for (i = 0; i < st->count; i++)
        st->pages[i].backlink_cnt = 0;
    for (i = 0; i < st->count; i++) {
        CsPage *p = &st->pages[i];
        for (j = 0; j < p->link_cnt; j++) {
            int target = cs_store_find(st, p->links[j]);
            if (target >= 0 && target != i)
                st->pages[target].backlink_cnt++;
        }
    }
}

static void make_unique_filename(const CsStore *st, const wchar_t *title, int exclude_idx, const wchar_t *ext, wchar_t *out, size_t cap);

int cs_store_append_memory_page(CsStore *st, const wchar_t *title, const wchar_t *body,
                                int64_t created, int64_t updated, int64_t last_accessed, int pinned)
{
    CsPage *p;
    int idx;
    if (!st || !ensure_page_cap(st)) return -1;
    idx = st->count++;
    p = &st->pages[idx];
    memset(p, 0, sizeof(*p));
    normalize_crlf(body ? body : L"", &p->body, &p->body_len);
    page_parse_content(p);
    if (title && title[0] && _wcsicmp(p->title, L"Untitled") == 0) {
        wcsncpy(p->title, title, CS_MAX_TITLE - 1);
        p->title[CS_MAX_TITLE - 1] = L'\0';
    }
    make_unique_filename(st, p->title, idx, ext_str_from_mode(st->default_ext), p->filename, MAX_PATH);
    p->created = created;
    p->updated = updated;
    p->last_accessed = last_accessed;
    p->pinned = pinned ? 1 : 0;
    return idx;
}

int cs_store_reload(CsStore *st)
{
    static const wchar_t *exts[4] = { L"*.md", L"*.sb", L"*.scb", L"*.txt" };
    int ei;

    if (st->is_vault) {
        hn_vault_reload(st);
        return st->count;
    }

    cs_store_clear_pages(st);

    for (ei = 0; ei < 4; ei++) {
        wchar_t pat[MAX_PATH * 2];
        WIN32_FIND_DATAW fd;
        HANDLE hf;
        _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, exts[ei]);
        pat[MAX_PATH * 2 - 1] = L'\0';

        hf = FindFirstFileW(pat, &fd);
        if (hf != INVALID_HANDLE_VALUE) {
            do {
                wchar_t full[MAX_PATH * 2];
                HANDLE h;
                LARGE_INTEGER fsz;
                char *raw;
                DWORD rd = 0;
                wchar_t *wraw;
                CsPage *p;

                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                if (fd.cFileName[0] == L'_') continue;

                _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, fd.cFileName);
                full[MAX_PATH * 2 - 1] = L'\0';

                h = CreateFileW(full, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
                if (h == INVALID_HANDLE_VALUE) continue;
                if (!GetFileSizeEx(h, &fsz) || fsz.QuadPart < 0 || fsz.QuadPart > (16LL << 20)) {
                    CloseHandle(h);
                    continue;
                }
                raw = (char *)malloc((size_t)fsz.QuadPart + 1);
                if (!raw) {
                    CloseHandle(h);
                    continue;
                }
                if (fsz.QuadPart > 0)
                    ReadFile(h, raw, (DWORD)fsz.QuadPart, &rd, NULL);
                raw[rd] = '\0';
                CloseHandle(h);

                wraw = cs_decode_text_auto(raw, (size_t)rd);
                free(raw);
                if (!wraw) continue;

                if (!ensure_page_cap(st)) {
                    free(wraw);
                    break;
                }
                p = &st->pages[st->count++];
                memset(p, 0, sizeof(*p));
                wcsncpy(p->filename, fd.cFileName, MAX_PATH - 1);
                p->filename[MAX_PATH - 1] = L'\0';
                normalize_crlf(wraw, &p->body, &p->body_len);
                free(wraw);
                p->created = filetime_to_unix(&fd.ftCreationTime);
                p->updated = filetime_to_unix(&fd.ftLastWriteTime);
                page_parse_content(p);
            } while (FindNextFileW(hf, &fd));
            FindClose(hf);
        }
    }

    load_pins_meta(st);
    cs_store_rebuild_backlinks(st);
    return st->count;
}

int cs_store_find(const CsStore *st, const wchar_t *title)
{
    int i;
    size_t tlen;
    if (!title || !title[0]) return -1;
    for (i = 0; i < st->count; i++) {
        if (_wcsicmp(st->pages[i].title, title) == 0)
            return i;
    }
    /* Fallback: match trailing "/<title>" for hierarchical titles (e.g. "Folder/Note") */
    if (!wcschr(title, L'/')) {
        tlen = wcslen(title);
        for (i = 0; i < st->count; i++) {
            const wchar_t *pt = st->pages[i].title;
            size_t plen = wcslen(pt);
            if (plen > tlen && pt[plen - tlen - 1] == L'/' &&
                _wcsicmp(pt + plen - tlen, title) == 0)
                return i;
        }
    }
    return -1;
}

static void make_unique_filename(const CsStore *st, const wchar_t *title, int exclude_idx, const wchar_t *ext, wchar_t *out, size_t cap)
{
    wchar_t base[MAX_PATH];
    size_t ext_len;
    int suffix = 0;
    if (!ext || !ext[0]) ext = L".md";
    ext_len = wcslen(ext);
    title_to_safe_filename(title, ext, base, MAX_PATH);
    wcsncpy(out, base, cap - 1);
    out[cap - 1] = L'\0';

    for (;;) {
        int dup = 0, i;
        for (i = 0; i < st->count; i++) {
            if (i != exclude_idx && _wcsicmp(st->pages[i].filename, out) == 0) {
                dup = 1;
                break;
            }
        }
        if (!dup) break;
        suffix++;
        {
            wchar_t stem[MAX_PATH];
            size_t blen = wcslen(base);
            if (blen > ext_len) blen -= ext_len;
            if (blen > MAX_PATH - 16) blen = MAX_PATH - 16;
            memcpy(stem, base, blen * sizeof(wchar_t));
            stem[blen] = L'\0';
            _snwprintf(out, cap - 1, L"%ls_%d%ls", stem, suffix, ext);
            out[cap - 1] = L'\0';
        }
    }
}

int cs_store_create_or_open(CsStore *st, const wchar_t *title, const wchar_t *initial_body)
{
    int idx = cs_store_find(st, title);
    CsPage *p;
    wchar_t *full_text;
    size_t tlen, blen;
    int64_t now = (int64_t)time(NULL);

    if (idx >= 0) return idx;
    if (!ensure_page_cap(st)) return -1;

    tlen = title ? wcslen(title) : 0;
    blen = initial_body ? wcslen(initial_body) : 0;
    full_text = (wchar_t *)malloc((tlen + blen + 12) * sizeof(wchar_t));
    if (!full_text) return -1;

    {
        const wchar_t *tpre = (st->default_ext == CS_EXT_MD &&
                               !(title && title[0] == L'#' && (title[1] == L' ' || title[1] == L'\t')))
                              ? L"# " : L"";
        if (blen > 0)
            swprintf(full_text, tlen + blen + 11, L"%ls%ls\r\n%ls", tpre, title ? title : L"Untitled", initial_body);
        else
            swprintf(full_text, tlen + 11, L"%ls%ls\r\n", tpre, title ? title : L"Untitled");
    }

    idx = st->count++;
    p = &st->pages[idx];
    memset(p, 0, sizeof(*p));
    normalize_crlf(full_text, &p->body, &p->body_len);
    free(full_text);

    page_parse_content(p);
    make_unique_filename(st, p->title, idx, ext_str_from_mode(st->default_ext), p->filename, MAX_PATH);
    p->created = now;
    p->updated = now;
    if (st->is_vault) hn_vault_save(st);
    else write_page_file(st, p);
    cs_store_rebuild_backlinks(st);
    return idx;
}

int cs_store_save_page(CsStore *st, int idx, const wchar_t *full_text)
{
    CsPage *p;
    wchar_t old_filename[MAX_PATH];
    wchar_t old_title[CS_MAX_TITLE];
    wchar_t new_filename[MAX_PATH];
    wchar_t *norm = NULL;
    size_t nlen = 0;

    if (idx < 0 || idx >= st->count) return 0;
    p = &st->pages[idx];

    normalize_crlf(full_text ? full_text : L"", &norm, &nlen);
    if (!norm) return 0;

    /* Skip disk write if identical */
    if (p->body && wcscmp(p->body, norm) == 0) {
        free(norm);
        return 1;
    }

    wcsncpy(old_filename, p->filename, MAX_PATH - 1);
    old_filename[MAX_PATH - 1] = L'\0';
    wcsncpy(old_title, p->title, CS_MAX_TITLE - 1);
    old_title[CS_MAX_TITLE - 1] = L'\0';

    free(p->body);
    p->body = norm;
    p->body_len = nlen;
    p->updated = (int64_t)time(NULL);
    page_parse_content(p);

    if (st->is_vault) {
        make_unique_filename(st, p->title, idx, ext_str_from_mode(st->default_ext), p->filename, MAX_PATH);
        hn_vault_save(st);
        cs_store_rebuild_backlinks(st);
        return 1;
    }

    {
        const wchar_t *oext = wcsrchr(old_filename, L'.');
        const wchar_t *keep_ext = (oext && (_wcsicmp(oext, L".md") == 0 || _wcsicmp(oext, L".sb") == 0 ||
                                            _wcsicmp(oext, L".scb") == 0 || _wcsicmp(oext, L".txt") == 0))
            ? oext : ext_str_from_mode(st->default_ext);
        make_unique_filename(st, p->title, idx, keep_ext, new_filename, MAX_PATH);
    }
    if (_wcsicmp(old_filename, new_filename) != 0) {
        wchar_t old_full[MAX_PATH * 2], new_full[MAX_PATH * 2];
        _snwprintf(old_full, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, old_filename);
        _snwprintf(new_full, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, new_filename);
        old_full[MAX_PATH * 2 - 1] = L'\0';
        new_full[MAX_PATH * 2 - 1] = L'\0';
        MoveFileExW(old_full, new_full, MOVEFILE_REPLACE_EXISTING);
        wcsncpy(p->filename, new_filename, MAX_PATH - 1);
        p->filename[MAX_PATH - 1] = L'\0';
    }

    write_page_file(st, p);
    if ((p->pinned || p->last_accessed > 0) && _wcsicmp(old_title, p->title) != 0)
        save_pins_meta(st);
    cs_store_rebuild_backlinks(st);
    return 1;
}

void cs_store_toggle_pin(CsStore *st, int idx)
{
    if (idx < 0 || idx >= st->count) return;
    st->pages[idx].pinned = !st->pages[idx].pinned;
    if (st->is_vault) hn_vault_save(st);
    else save_pins_meta(st);
}

void cs_store_record_access(CsStore *st, int idx)
{
    if (!st || idx < 0 || idx >= st->count) return;
    st->pages[idx].last_accessed = (int64_t)time(NULL);
    if (st->is_vault) hn_vault_save(st);
    else save_pins_meta(st);
}

static const CsStore *g_recent_st = NULL;
static int cmp_recent_idx(const void *a, const void *b)
{
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    int64_t ta = g_recent_st->pages[ia].last_accessed;
    int64_t tb = g_recent_st->pages[ib].last_accessed;
    if (ta != tb) return (tb > ta) ? 1 : -1;
    return _wcsicmp(g_recent_st->pages[ia].title, g_recent_st->pages[ib].title);
}

int cs_store_get_recent_accessed(const CsStore *st, int *out_indices, int max_out)
{
    int *tmp;
    int i, cnt = 0;
    if (!st || !out_indices || max_out <= 0 || st->count <= 0) return 0;
    tmp = (int *)malloc((size_t)st->count * sizeof(int));
    if (!tmp) return 0;
    for (i = 0; i < st->count; i++) {
        if (st->pages[i].last_accessed > 0)
            tmp[cnt++] = i;
    }
    if (cnt > 1) {
        g_recent_st = st;
        qsort(tmp, (size_t)cnt, sizeof(int), cmp_recent_idx);
    }
    if (cnt > max_out) cnt = max_out;
    for (i = 0; i < cnt; i++) out_indices[i] = tmp[i];
    free(tmp);
    return cnt;
}

int cs_store_delete_page(CsStore *st, int idx)
{
    wchar_t full[MAX_PATH * 2];
    int was_pinned;
    if (idx < 0 || idx >= st->count) return 0;

    if (!st->is_vault) {
        _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, st->pages[idx].filename);
        full[MAX_PATH * 2 - 1] = L'\0';
        DeleteFileW(full);
    }

    was_pinned = st->pages[idx].pinned;
    if (st->pages[idx].body) {
        if (st->is_vault)
            SecureZeroMemory(st->pages[idx].body, (st->pages[idx].body_len + 1) * sizeof(wchar_t));
        free(st->pages[idx].body);
    }
    page_free_links(&st->pages[idx]);

    if (idx < st->count - 1) {
        memmove(&st->pages[idx], &st->pages[idx + 1], (size_t)(st->count - 1 - idx) * sizeof(CsPage));
    }
    st->count--;
    if (st->is_vault) hn_vault_save(st);
    else if (was_pinned) save_pins_meta(st);
    cs_store_rebuild_backlinks(st);
    return 1;
}

/* -------------------------------------------------------------------------
 * 1-hop & 2-hop Link Graph (Cosense core feature)
 * ------------------------------------------------------------------------- */
static int page_has_link(const CsPage *p, const wchar_t *target)
{
    int i;
    for (i = 0; i < p->link_cnt; i++) {
        if (_wcsicmp(p->links[i], target) == 0)
            return 1;
    }
    return 0;
}

static void hop_group_add(CsHopGroup *g, int page_idx)
{
    int i;
    for (i = 0; i < g->count; i++) {
        if (g->page_indices[i] == page_idx) return;
    }
    if (g->count >= CS_MAX_HOPS) return;
    if (g->count >= g->cap) {
        int ncap = g->cap ? g->cap * 2 : 16;
        int *ni = (int *)realloc(g->page_indices, (size_t)ncap * sizeof(int));
        if (!ni) return;
        g->page_indices = ni;
        g->cap = ncap;
    }
    g->page_indices[g->count++] = page_idx;
}

static CsHopGroup *hop_result_add_group(CsHopResult *r, const wchar_t *hub)
{
    if (r->group_cnt >= r->group_cap) {
        int ncap = r->group_cap ? r->group_cap * 2 : 8;
        CsHopGroup *ng = (CsHopGroup *)realloc(r->groups, (size_t)ncap * sizeof(CsHopGroup));
        if (!ng) return NULL;
        r->groups = ng;
        r->group_cap = ncap;
    }
    {
        CsHopGroup *g = &r->groups[r->group_cnt++];
        memset(g, 0, sizeof(*g));
        if (hub) {
            wcsncpy(g->hub, hub, CS_MAX_TITLE - 1);
            g->hub[CS_MAX_TITLE - 1] = L'\0';
        }
        return g;
    }
}

void cs_hop_result_free(CsHopResult *r)
{
    int i;
    for (i = 0; i < r->group_cnt; i++)
        free(r->groups[i].page_indices);
    free(r->groups);
    memset(r, 0, sizeof(*r));
}

void cs_store_get_hops(const CsStore *st, int page_idx, CsHopResult *out)
{
    const CsPage *cur;
    CsHopGroup *g1;
    int i, j;
    unsigned char *in_hop1;

    memset(out, 0, sizeof(*out));
    if (page_idx < 0 || page_idx >= st->count) return;
    cur = &st->pages[page_idx];

    in_hop1 = (unsigned char *)calloc((size_t)(st->count + 1), 1);
    if (!in_hop1) return;
    in_hop1[page_idx] = 1;

    /* Group 0: 1-hop Links (direct outgoing + direct backlinks) */
    g1 = hop_result_add_group(out, L"");
    if (g1) {
        /* Outgoing links to existing pages */
        for (i = 0; i < cur->link_cnt; i++) {
            int t = cs_store_find(st, cur->links[i]);
            if (t >= 0 && !in_hop1[t]) {
                hop_group_add(g1, t);
                in_hop1[t] = 1;
            }
        }
        /* Direct backlinks (pages that link to cur->title) */
        for (i = 0; i < st->count; i++) {
            if (!in_hop1[i] && page_has_link(&st->pages[i], cur->title)) {
                hop_group_add(g1, i);
                in_hop1[i] = 1;
            }
        }
        if (g1->count == 0) {
            out->group_cnt--;
            free(g1->page_indices);
        }
    }

    /* 2-hop groups: for each outgoing link/tag `hub` of cur, find OTHER pages sharing `hub` */
    for (i = 0; i < cur->link_cnt; i++) {
        const wchar_t *hub = cur->links[i];
        int hub_page = cs_store_find(st, hub);
        CsHopGroup tmp;
        memset(&tmp, 0, sizeof(tmp));

        for (j = 0; j < st->count; j++) {
            if (j == page_idx || j == hub_page || in_hop1[j]) continue;
            if (page_has_link(&st->pages[j], hub)) {
                hop_group_add(&tmp, j);
            }
        }
        /* Also include pages that `hub_page` itself links to */
        if (hub_page >= 0) {
            const CsPage *hp = &st->pages[hub_page];
            for (j = 0; j < hp->link_cnt; j++) {
                int t2 = cs_store_find(st, hp->links[j]);
                if (t2 >= 0 && t2 != page_idx && t2 != hub_page && !in_hop1[t2]) {
                    hop_group_add(&tmp, t2);
                }
            }
        }

        if (tmp.count > 0) {
            CsHopGroup *g2 = hop_result_add_group(out, hub);
            if (g2) {
                g2->page_indices = tmp.page_indices;
                g2->count = tmp.count;
                g2->cap = tmp.cap;
            } else {
                free(tmp.page_indices);
            }
        } else {
            free(tmp.page_indices);
        }
    }

    free(in_hop1);
}

/* -------------------------------------------------------------------------
 * Incremental search & sort
 * ------------------------------------------------------------------------- */
static int wstr_contains_ci(const wchar_t *hay, const wchar_t *needle)
{
    size_t nlen;
    if (!needle || !needle[0]) return 1;
    if (!hay || !hay[0]) return 0;
    nlen = wcslen(needle);
    while (*hay) {
        if (towlower(*hay) == towlower(needle[0])) {
            size_t k = 1;
            while (k < nlen && hay[k] && towlower(hay[k]) == towlower(needle[k]))
                k++;
            if (k == nlen) return 1;
        }
        hay++;
    }
    return 0;
}

typedef struct SortCtx {
    const CsStore *st;
    int sort_mode;
} SortCtx;

static SortCtx g_sort_ctx;

static int cmp_page_idx(const void *a, const void *b)
{
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    const CsPage *pa = &g_sort_ctx.st->pages[ia];
    const CsPage *pb = &g_sort_ctx.st->pages[ib];

    if (pa->pinned != pb->pinned)
        return pb->pinned - pa->pinned;

    switch (g_sort_ctx.sort_mode) {
    case CS_SORT_CREATED:
        if (pa->created != pb->created)
            return (pb->created > pa->created) ? 1 : -1;
        break;
    case CS_SORT_TITLE:
        return _wcsicmp(pa->title, pb->title);
    case CS_SORT_LINKS: {
        int la = pa->link_cnt + pa->backlink_cnt;
        int lb = pb->link_cnt + pb->backlink_cnt;
        if (la != lb) return lb - la;
        break;
    }
    case CS_SORT_ACCESSED:
        if (pa->last_accessed != pb->last_accessed)
            return (pb->last_accessed > pa->last_accessed) ? 1 : -1;
        if (pa->updated != pb->updated)
            return (pb->updated > pa->updated) ? 1 : -1;
        break;
    case CS_SORT_UPDATED:
    default:
        if (pa->updated != pb->updated)
            return (pb->updated > pa->updated) ? 1 : -1;
        break;
    }
    return _wcsicmp(pa->title, pb->title);
}

int cs_store_query(const CsStore *st, const wchar_t *query, int sort_mode, int *out_indices, int max_out)
{
    wchar_t qbuf[256];
    wchar_t *toks[12];
    int ntok = 0;
    int i, cnt = 0;

    if (query && query[0]) {
        wchar_t *p;
        wcsncpy(qbuf, query, 255);
        qbuf[255] = L'\0';
        p = qbuf;
        while (*p && ntok < 12) {
            while (*p == L' ' || *p == L'\t' || *p == 0x3000) p++;
            if (!*p) break;
            toks[ntok++] = p;
            while (*p && *p != L' ' && *p != L'\t' && *p != 0x3000) p++;
            if (*p) *p++ = L'\0';
        }
    }

    for (i = 0; i < st->count && cnt < max_out; i++) {
        int ok = 1, k;
        const CsPage *p = &st->pages[i];
        for (k = 0; k < ntok; k++) {
            if (!wstr_contains_ci(p->title, toks[k]) &&
                !wstr_contains_ci(p->body, toks[k])) {
                ok = 0;
                break;
            }
        }
        if (ok) out_indices[cnt++] = i;
    }

    if (cnt > 1) {
        g_sort_ctx.st = st;
        g_sort_ctx.sort_mode = sort_mode;
        qsort(out_indices, (size_t)cnt, sizeof(int), cmp_page_idx);
    }
    return cnt;
}

/* -------------------------------------------------------------------------
 * Assets (image copy & clipboard HBITMAP -> PNG via WIC)
 * ------------------------------------------------------------------------- */
static void doc_name_to_subdir(const wchar_t *doc_name, wchar_t *out, size_t cap)
{
    size_t i = 0, o = 0;
    const wchar_t *base, *dot;
    size_t slen;
    out[0] = L'\0';
    if (!doc_name || !doc_name[0] || cap < 2) return;
    base = wcsrchr(doc_name, L'\\');
    if (base) doc_name = base + 1;
    base = wcsrchr(doc_name, L'/');
    if (base) doc_name = base + 1;

    slen = wcslen(doc_name);
    dot = wcsrchr(doc_name, L'.');
    if (dot && dot > doc_name &&
        (_wcsicmp(dot, L".md") == 0 || _wcsicmp(dot, L".sb") == 0 ||
         _wcsicmp(dot, L".scb") == 0 || _wcsicmp(dot, L".txt") == 0)) {
        slen = (size_t)(dot - doc_name);
    }
    for (i = 0; i < slen && o + 1 < cap; i++) {
        wchar_t c = doc_name[i];
        if (c < 0x20 || c == L'\\' || c == L'/' || c == L':' || c == L'*' ||
            c == L'?' || c == L'"' || c == L'<' || c == L'>' || c == L'|') {
            out[o++] = L'_';
        } else {
            out[o++] = c;
        }
    }
    while (o > 0 && (out[o - 1] == L' ' || out[o - 1] == L'.')) o--;
    out[o] = L'\0';
}

int cs_store_copy_asset_file(const CsStore *st, const wchar_t *doc_name, const wchar_t *src_path, wchar_t *out_rel, size_t out_cap)
{
    const wchar_t *ext = wcsrchr(src_path, L'.');
    SYSTEMTIME stime;
    wchar_t sub[MAX_PATH], dir[MAX_PATH * 2], fname[128], dst[MAX_PATH * 2];
    static unsigned int seq = 0;

    if (!ext) ext = L".png";
    GetLocalTime(&stime);
    seq++;
    _snwprintf(fname, 127, L"img_%04d%02d%02d_%02d%02d%02d_%u%ls",
               stime.wYear, stime.wMonth, stime.wDay,
               stime.wHour, stime.wMinute, stime.wSecond, seq, ext);
    fname[127] = L'\0';

    CreateDirectoryW(st->assets_dir, NULL);
    doc_name_to_subdir(doc_name, sub, MAX_PATH);
    if (sub[0]) {
        _snwprintf(dir, MAX_PATH * 2 - 1, L"%ls\\%ls", st->assets_dir, sub);
        dir[MAX_PATH * 2 - 1] = L'\0';
        CreateDirectoryW(dir, NULL);
        _snwprintf(dst, MAX_PATH * 2 - 1, L"%ls\\%ls", dir, fname);
        dst[MAX_PATH * 2 - 1] = L'\0';
    } else {
        _snwprintf(dst, MAX_PATH * 2 - 1, L"%ls\\%ls", st->assets_dir, fname);
        dst[MAX_PATH * 2 - 1] = L'\0';
    }

    if (!CopyFileW(src_path, dst, FALSE))
        return 0;

    if (sub[0])
        _snwprintf(out_rel, out_cap - 1, L"./image/%ls/%ls", sub, fname);
    else
        _snwprintf(out_rel, out_cap - 1, L"./image/%ls", fname);
    out_rel[out_cap - 1] = L'\0';
    return 1;
}

int cs_store_save_dib_asset(const CsStore *st, const wchar_t *doc_name, HBITMAP hbm, wchar_t *out_rel, size_t out_cap)
{
    IWICImagingFactory *fac = NULL;
    IWICBitmap *wbmp = NULL;
    IWICStream *stream = NULL;
    IWICBitmapEncoder *enc = NULL;
    IWICBitmapFrameEncode *frame = NULL;
    SYSTEMTIME stime;
    wchar_t sub[MAX_PATH], dir[MAX_PATH * 2], fname[128], dst[MAX_PATH * 2];
    static unsigned int seq = 0;
    int ok = 0;

    if (!hbm) return 0;
    GetLocalTime(&stime);
    seq++;
    _snwprintf(fname, 127, L"clip_%04d%02d%02d_%02d%02d%02d_%u.png",
               stime.wYear, stime.wMonth, stime.wDay,
               stime.wHour, stime.wMinute, stime.wSecond, seq);
    fname[127] = L'\0';

    CreateDirectoryW(st->assets_dir, NULL);
    doc_name_to_subdir(doc_name, sub, MAX_PATH);
    if (sub[0]) {
        _snwprintf(dir, MAX_PATH * 2 - 1, L"%ls\\%ls", st->assets_dir, sub);
        dir[MAX_PATH * 2 - 1] = L'\0';
        CreateDirectoryW(dir, NULL);
        _snwprintf(dst, MAX_PATH * 2 - 1, L"%ls\\%ls", dir, fname);
        dst[MAX_PATH * 2 - 1] = L'\0';
    } else {
        _snwprintf(dst, MAX_PATH * 2 - 1, L"%ls\\%ls", st->assets_dir, fname);
        dst[MAX_PATH * 2 - 1] = L'\0';
    }

    if (SUCCEEDED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                                   &IID_IWICImagingFactory, (void **)&fac)) && fac) {
        if (SUCCEEDED(IWICImagingFactory_CreateBitmapFromHBITMAP(fac, hbm, NULL, WICBitmapIgnoreAlpha, &wbmp)) && wbmp) {
            if (SUCCEEDED(IWICImagingFactory_CreateStream(fac, &stream)) && stream &&
                SUCCEEDED(IWICStream_InitializeFromFilename(stream, dst, GENERIC_WRITE)) &&
                SUCCEEDED(IWICImagingFactory_CreateEncoder(fac, &GUID_ContainerFormatPng, NULL, &enc)) && enc &&
                SUCCEEDED(IWICBitmapEncoder_Initialize(enc, (IStream *)stream, WICBitmapEncoderNoCache)) &&
                SUCCEEDED(IWICBitmapEncoder_CreateNewFrame(enc, &frame, NULL)) && frame &&
                SUCCEEDED(IWICBitmapFrameEncode_Initialize(frame, NULL)) &&
                SUCCEEDED(IWICBitmapFrameEncode_WriteSource(frame, (IWICBitmapSource *)wbmp, NULL)) &&
                SUCCEEDED(IWICBitmapFrameEncode_Commit(frame)) &&
                SUCCEEDED(IWICBitmapEncoder_Commit(enc))) {
                ok = 1;
            }
        }
    }
    if (frame) IWICBitmapFrameEncode_Release(frame);
    if (enc) IWICBitmapEncoder_Release(enc);
    if (stream) IWICStream_Release(stream);
    if (wbmp) IWICBitmap_Release(wbmp);
    if (fac) IWICImagingFactory_Release(fac);

    if (ok) {
        if (sub[0])
            _snwprintf(out_rel, out_cap - 1, L"./image/%ls/%ls", sub, fname);
        else
            _snwprintf(out_rel, out_cap - 1, L"./image/%ls", fname);
        out_rel[out_cap - 1] = L'\0';
    }
    return ok;
}

int cs_store_copy_attachment(const CsStore *st, const wchar_t *doc_name, const wchar_t *src_path, wchar_t *out_full, size_t out_cap)
{
    wchar_t root[MAX_PATH * 2], sub[MAX_PATH], dir[MAX_PATH * 2], dst[MAX_PATH * 2];
    const wchar_t *base, *dot;
    wchar_t stem[MAX_PATH], ext[64];
    int suffix = 0;

    if (!st || !src_path || !src_path[0]) return 0;
    base = wcsrchr(src_path, L'\\');
    if (base) base++;
    else {
        base = wcsrchr(src_path, L'/');
        base = base ? (base + 1) : src_path;
    }
    if (!base[0]) return 0;

    _snwprintf(root, MAX_PATH * 2 - 1, L"%ls\\assets", st->notes_dir);
    root[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(root, NULL);

    doc_name_to_subdir(doc_name, sub, MAX_PATH);
    if (sub[0]) {
        _snwprintf(dir, MAX_PATH * 2 - 1, L"%ls\\%ls", root, sub);
        dir[MAX_PATH * 2 - 1] = L'\0';
        CreateDirectoryW(dir, NULL);
    } else {
        wcsncpy(dir, root, MAX_PATH * 2 - 1);
        dir[MAX_PATH * 2 - 1] = L'\0';
    }

    dot = wcsrchr(base, L'.');
    if (dot && dot > base && wcslen(dot) < 60) {
        size_t sl = (size_t)(dot - base);
        if (sl >= MAX_PATH) sl = MAX_PATH - 1;
        memcpy(stem, base, sl * sizeof(wchar_t));
        stem[sl] = L'\0';
        wcsncpy(ext, dot, 63);
        ext[63] = L'\0';
    } else {
        wcsncpy(stem, base, MAX_PATH - 1);
        stem[MAX_PATH - 1] = L'\0';
        ext[0] = L'\0';
    }

    for (;;) {
        if (suffix == 0)
            _snwprintf(dst, MAX_PATH * 2 - 1, L"%ls\\%ls%ls", dir, stem, ext);
        else
            _snwprintf(dst, MAX_PATH * 2 - 1, L"%ls\\%ls_%d%ls", dir, stem, suffix, ext);
        dst[MAX_PATH * 2 - 1] = L'\0';
        if (GetFileAttributesW(dst) == INVALID_FILE_ATTRIBUTES) break;
        suffix++;
        if (suffix > 999) return 0;
    }

    if (!CopyFileW(src_path, dst, FALSE)) return 0;
    if (out_full && out_cap > 0) {
        wcsncpy(out_full, dst, out_cap - 1);
        out_full[out_cap - 1] = L'\0';
    }
    return 1;
}

int cs_store_list_attachments(const CsStore *st, const wchar_t *doc_name, wchar_t out_names[][MAX_PATH], wchar_t out_paths[][MAX_PATH * 2], int max_out)
{
    wchar_t sub[MAX_PATH], dir[MAX_PATH * 2], pat[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE hf;
    int cnt = 0;

    if (!st || !doc_name || !doc_name[0]) return 0;
    doc_name_to_subdir(doc_name, sub, MAX_PATH);
    if (!sub[0]) return 0;

    _snwprintf(dir, MAX_PATH * 2 - 1, L"%ls\\assets\\%ls", st->notes_dir, sub);
    dir[MAX_PATH * 2 - 1] = L'\0';
    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*.*", dir);
    pat[MAX_PATH * 2 - 1] = L'\0';

    hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (out_names && cnt < max_out) {
            wcsncpy(out_names[cnt], fd.cFileName, MAX_PATH - 1);
            out_names[cnt][MAX_PATH - 1] = L'\0';
        }
        if (out_paths && cnt < max_out) {
            _snwprintf(out_paths[cnt], MAX_PATH * 2 - 1, L"%ls\\%ls", dir, fd.cFileName);
            out_paths[cnt][MAX_PATH * 2 - 1] = L'\0';
        }
        cnt++;
        if (max_out > 0 && cnt >= max_out && (out_names || out_paths)) break;
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
    return cnt;
}

static void move_doc_subdir_if_exists(const wchar_t *src_root, const wchar_t *dst_root, const wchar_t *sub)
{
    wchar_t src_dir[MAX_PATH * 2], dst_dir[MAX_PATH * 2], pat[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE hf;
    DWORD attr;

    if (!sub || !sub[0]) return;
    _snwprintf(src_dir, MAX_PATH * 2 - 1, L"%ls\\%ls", src_root, sub);
    src_dir[MAX_PATH * 2 - 1] = L'\0';
    attr = GetFileAttributesW(src_dir);
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY)) return;

    CreateDirectoryW(dst_root, NULL);
    _snwprintf(dst_dir, MAX_PATH * 2 - 1, L"%ls\\%ls", dst_root, sub);
    dst_dir[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(dst_dir, NULL);

    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*.*", src_dir);
    pat[MAX_PATH * 2 - 1] = L'\0';
    hf = FindFirstFileW(pat, &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            wchar_t sf[MAX_PATH * 2], df[MAX_PATH * 2];
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            _snwprintf(sf, MAX_PATH * 2 - 1, L"%ls\\%ls", src_dir, fd.cFileName);
            _snwprintf(df, MAX_PATH * 2 - 1, L"%ls\\%ls", dst_dir, fd.cFileName);
            sf[MAX_PATH * 2 - 1] = L'\0';
            df[MAX_PATH * 2 - 1] = L'\0';
            if (!MoveFileExW(sf, df, MOVEFILE_COPY_ALLOWED | MOVEFILE_REPLACE_EXISTING)) {
                if (CopyFileW(sf, df, FALSE)) DeleteFileW(sf);
            }
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }
    RemoveDirectoryW(src_dir);
}

int cs_store_move_page_to_project(CsStore *st, int idx, const wchar_t *dst_notes_dir)
{
    wchar_t src_file[MAX_PATH * 2], dst_file[MAX_PATH * 2];
    wchar_t sub[MAX_PATH], src_img[MAX_PATH * 2], dst_img[MAX_PATH * 2];
    wchar_t src_att[MAX_PATH * 2], dst_att[MAX_PATH * 2];
    int was_pinned;

    if (!st || idx < 0 || idx >= st->count || !dst_notes_dir || !dst_notes_dir[0]) return 0;
    if (_wcsicmp(st->notes_dir, dst_notes_dir) == 0) return 0;

    CreateDirectoryW(dst_notes_dir, NULL);
    _snwprintf(src_file, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, st->pages[idx].filename);
    src_file[MAX_PATH * 2 - 1] = L'\0';
    _snwprintf(dst_file, MAX_PATH * 2 - 1, L"%ls\\%ls", dst_notes_dir, st->pages[idx].filename);
    dst_file[MAX_PATH * 2 - 1] = L'\0';

    if (!MoveFileExW(src_file, dst_file, MOVEFILE_COPY_ALLOWED | MOVEFILE_REPLACE_EXISTING)) {
        if (!CopyFileW(src_file, dst_file, FALSE)) return 0;
        DeleteFileW(src_file);
    }

    doc_name_to_subdir(st->pages[idx].filename, sub, MAX_PATH);
    if (sub[0]) {
        _snwprintf(src_img, MAX_PATH * 2 - 1, L"%ls\\image", st->notes_dir);
        _snwprintf(dst_img, MAX_PATH * 2 - 1, L"%ls\\image", dst_notes_dir);
        src_img[MAX_PATH * 2 - 1] = L'\0'; dst_img[MAX_PATH * 2 - 1] = L'\0';
        move_doc_subdir_if_exists(src_img, dst_img, sub);

        _snwprintf(src_att, MAX_PATH * 2 - 1, L"%ls\\assets", st->notes_dir);
        _snwprintf(dst_att, MAX_PATH * 2 - 1, L"%ls\\assets", dst_notes_dir);
        src_att[MAX_PATH * 2 - 1] = L'\0'; dst_att[MAX_PATH * 2 - 1] = L'\0';
        move_doc_subdir_if_exists(src_att, dst_att, sub);
    }

    was_pinned = st->pages[idx].pinned || (st->pages[idx].last_accessed > 0);
    free(st->pages[idx].body);
    page_free_links(&st->pages[idx]);
    if (idx < st->count - 1) {
        memmove(&st->pages[idx], &st->pages[idx + 1], (size_t)(st->count - 1 - idx) * sizeof(CsPage));
    }
    st->count--;
    if (was_pinned) save_pins_meta(st);
    cs_store_rebuild_backlinks(st);
    return 1;
}

/* -------------------------------------------------------------------------
 * Cosense (Scrapbox) Export JSON Import / Export
 * ------------------------------------------------------------------------- */
static void json_write_escaped(FILE *fp, const char *u8)
{
    const unsigned char *p = (const unsigned char *)u8;
    fputc('"', fp);
    while (*p) {
        if (*p == '"') fputs("\\\"", fp);
        else if (*p == '\\') fputs("\\\\", fp);
        else if (*p == '\b') fputs("\\b", fp);
        else if (*p == '\f') fputs("\\f", fp);
        else if (*p == '\n') fputs("\\n", fp);
        else if (*p == '\r') fputs("\\r", fp);
        else if (*p == '\t') fputs("\\t", fp);
        else if (*p < 0x20) fprintf(fp, "\\u%04x", *p);
        else fputc(*p, fp);
        p++;
    }
    fputc('"', fp);
}

/* -------------------------------------------------------------------------
 * Bidirectional Markdown <-> Cosense Syntax Converters
 * ------------------------------------------------------------------------- */
typedef struct ConvWBuf {
    wchar_t *data;
    size_t   len;
    size_t   cap;
} ConvWBuf;

static int cw_app(ConvWBuf *b, const wchar_t *s, size_t n)
{
    if (n == 0) return 1;
    if (b->len + n + 1 > b->cap) {
        size_t ncap = b->cap ? b->cap * 2 : 2048;
        wchar_t *nd;
        while (ncap < b->len + n + 1) ncap *= 2;
        nd = (wchar_t *)realloc(b->data, ncap * sizeof(wchar_t));
        if (!nd) return 0;
        b->data = nd;
        b->cap = ncap;
    }
    memcpy(b->data + b->len, s, n * sizeof(wchar_t));
    b->len += n;
    b->data[b->len] = L'\0';
    return 1;
}

static int cw_str(ConvWBuf *b, const wchar_t *s)
{
    return s ? cw_app(b, s, wcslen(s)) : 1;
}

static void convert_md_inline_to_cosense(ConvWBuf *out, const wchar_t *s, const wchar_t *eol)
{
    const wchar_t *q = s;
    while (q < eol) {
        /* Inline code `...` stays as-is */
        if (*q == L'`') {
            const wchar_t *cl = q + 1;
            while (cl < eol && *cl != L'`') cl++;
            if (cl < eol) {
                cw_app(out, q, (size_t)(cl - q + 1));
                q = cl + 1;
                continue;
            }
        }
        /* Bold **text** -> [* text] */
        if (q + 1 < eol && q[0] == L'*' && q[1] == L'*') {
            const wchar_t *cl = q + 2;
            while (cl + 1 < eol && !(cl[0] == L'*' && cl[1] == L'*')) cl++;
            if (cl + 1 < eol && cl > q + 2) {
                cw_str(out, L"[* ");
                cw_app(out, q + 2, (size_t)(cl - (q + 2)));
                cw_str(out, L"]");
                q = cl + 2;
                continue;
            }
        }
        /* Strike ~~text~~ -> [- text] */
        if (q + 1 < eol && q[0] == L'~' && q[1] == L'~') {
            const wchar_t *cl = q + 2;
            while (cl + 1 < eol && !(cl[0] == L'~' && cl[1] == L'~')) cl++;
            if (cl + 1 < eol && cl > q + 2) {
                cw_str(out, L"[- ");
                cw_app(out, q + 2, (size_t)(cl - (q + 2)));
                cw_str(out, L"]");
                q = cl + 2;
                continue;
            }
        }
        /* Image ![alt](url) -> [url] */
        if (q[0] == L'!' && q + 1 < eol && q[1] == L'[') {
            const wchar_t *cb = q + 2;
            while (cb < eol && *cb != L']') cb++;
            if (cb + 2 < eol && cb[1] == L'(') {
                const wchar_t *cp = cb + 2;
                while (cp < eol && *cp != L')') cp++;
                if (cp < eol && cp > cb + 2) {
                    cw_str(out, L"[");
                    cw_app(out, cb + 2, (size_t)(cp - (cb + 2)));
                    cw_str(out, L"]");
                    q = cp + 1;
                    continue;
                }
            }
        }
        /* WikiLink [[folder/Title#Heading|Alias]] -> [Title] */
        if (q[0] == L'[' && q + 1 < eol && q[1] == L'[') {
            const wchar_t *cl = q + 2;
            while (cl + 1 < eol && !(cl[0] == L']' && cl[1] == L']')) cl++;
            if (cl + 1 < eol && cl > q + 2) {
                const wchar_t *st = q + 2;
                const wchar_t *ed = st;
                const wchar_t *sl;
                while (ed < cl && *ed != L'|' && *ed != L'#') ed++;
                for (sl = ed; sl > st; sl--) {
                    if (sl[-1] == L'/' || sl[-1] == L'\\') { st = sl; break; }
                }
                cw_str(out, L"[");
                cw_app(out, st, (size_t)(ed - st));
                cw_str(out, L"]");
                q = cl + 2;
                continue;
            }
        }
        /* Markdown link [label](url) -> [label url] */
        if (q[0] == L'[') {
            const wchar_t *cb = q + 1;
            while (cb < eol && *cb != L']') cb++;
            if (cb + 2 < eol && cb[1] == L'(') {
                const wchar_t *cp = cb + 2;
                while (cp < eol && *cp != L')') cp++;
                if (cp < eol && cp > cb + 2) {
                    cw_str(out, L"[");
                    if (cb > q + 1) {
                        cw_app(out, q + 1, (size_t)(cb - (q + 1)));
                        cw_str(out, L" ");
                    }
                    cw_app(out, cb + 2, (size_t)(cp - (cb + 2)));
                    cw_str(out, L"]");
                    q = cp + 1;
                    continue;
                }
            }
        }
        cw_app(out, q, 1);
        q++;
    }
}

wchar_t *cs_convert_md_to_cosense(const wchar_t *text)
{
    ConvWBuf out = {0};
    const wchar_t *p = text ? text : L"";
    int line_no = 0;
    int in_fence = 0;

    while (*p || line_no == 0) {
        const wchar_t *eol = p;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;

        if (line_no == 0) {
            /* Line 1: strip leading "# " */
            const wchar_t *ts = p;
            while (ts < eol && *ts == L'#') ts++;
            if (ts > p && ts < eol && (*ts == L' ' || *ts == L'\t')) {
                while (ts < eol && (*ts == L' ' || *ts == L'\t')) ts++;
            } else {
                ts = p;
            }
            cw_app(&out, ts, (size_t)(eol - ts));
        } else {
            const wchar_t *t = p;
            int spaces = 0;
            while (t < eol && (*t == L' ' || *t == L'\t')) {
                spaces += (*t == L'\t') ? 2 : 1;
                t++;
            }

            if ((size_t)(eol - t) >= 3 && t[0] == L'`' && t[1] == L'`' && t[2] == L'`') {
                if (!in_fence) {
                    const wchar_t *lang = t + 3;
                    while (lang < eol && (*lang == L' ' || *lang == L'\t')) lang++;
                    in_fence = 1;
                    cw_str(&out, L"code:snippet");
                    if (lang < eol) {
                        cw_str(&out, L".");
                        cw_app(&out, lang, (size_t)(eol - lang));
                    } else {
                        cw_str(&out, L".txt");
                    }
                } else {
                    in_fence = 0;
                    /* Skip closing fence line */
                    line_no++;
                    if (*eol == L'\r' && eol[1] == L'\n') p = eol + 2;
                    else if (*eol == L'\r' || *eol == L'\n') p = eol + 1;
                    else break;
                    continue;
                }
            } else if (in_fence) {
                cw_str(&out, L" ");
                cw_app(&out, p, (size_t)(eol - p));
            } else if (t < eol && *t == L'#') {
                const wchar_t *hs = t;
                int hcnt = 0;
                while (hs < eol && *hs == L'#') { hs++; hcnt++; }
                if (hs < eol && (*hs == L' ' || *hs == L'\t')) {
                    while (hs < eol && (*hs == L' ' || *hs == L'\t')) hs++;
                    cw_str(&out, (hcnt == 1) ? L"[*** " : (hcnt == 2 ? L"[** " : L"[* "));
                    convert_md_inline_to_cosense(&out, hs, eol);
                    cw_str(&out, L"]");
                } else {
                    convert_md_inline_to_cosense(&out, p, eol);
                }
            } else if (t + 1 < eol && (*t == L'-' || *t == L'*') && t[1] == L' ') {
                int level = spaces / 2 + 1;
                int k;
                const wchar_t *body = t + 2;
                for (k = 0; k < level; k++) cw_str(&out, L" ");
                convert_md_inline_to_cosense(&out, body, eol);
            } else {
                convert_md_inline_to_cosense(&out, p, eol);
            }
        }

        line_no++;
        if (*eol == L'\r' && eol[1] == L'\n') {
            cw_str(&out, L"\r\n");
            p = eol + 2;
        } else if (*eol == L'\r' || *eol == L'\n') {
            cw_str(&out, L"\r\n");
            p = eol + 1;
        } else {
            break;
        }
    }
    return out.data ? out.data : (wchar_t *)calloc(1, sizeof(wchar_t));
}

static void convert_cosense_inline_to_md(ConvWBuf *out, const wchar_t *s, const wchar_t *eol)
{
    const wchar_t *q = s;
    while (q < eol) {
        if (*q == L'`') {
            const wchar_t *cl = q + 1;
            while (cl < eol && *cl != L'`') cl++;
            if (cl < eol) {
                cw_app(out, q, (size_t)(cl - q + 1));
                q = cl + 1;
                continue;
            }
        }
        /* Keep existing [[wikilink]] or ![alt](url) as-is */
        if (q[0] == L'[' && q + 1 < eol && q[1] == L'[') {
            const wchar_t *cl = q + 2;
            while (cl + 1 < eol && !(cl[0] == L']' && cl[1] == L']')) cl++;
            if (cl + 1 < eol) {
                cw_app(out, q, (size_t)(cl + 2 - q));
                q = cl + 2;
                continue;
            }
        }
        if (q[0] == L'!' && q + 1 < eol && q[1] == L'[') {
            cw_app(out, q, 1);
            q++;
            continue;
        }
        if (q[0] == L'[') {
            const wchar_t *cl = q + 1;
            while (cl < eol && *cl != L']') cl++;
            if (cl < eol && cl > q + 1) {
                /* Skip Markdown [label](url) */
                if (cl + 1 < eol && cl[1] == L'(') {
                    const wchar_t *cp = cl + 2;
                    while (cp < eol && *cp != L')') cp++;
                    if (cp < eol) {
                        cw_app(out, q, (size_t)(cp + 1 - q));
                        q = cp + 1;
                        continue;
                    }
                }
                {
                    const wchar_t *in = q + 1;
                    size_t ilen = (size_t)(cl - in);
                    /* Decoration: [* text], [/ text], [- text], [_ text] */
                    if ((in[0] == L'*' || in[0] == L'/' || in[0] == L'-' || in[0] == L'_') &&
                        ilen >= 3) {
                        const wchar_t *sp = in;
                        while (sp < cl && *sp == in[0]) sp++;
                        if (sp < cl && *sp == L' ') {
                            const wchar_t *txt = sp + 1;
                            size_t tlen = (size_t)(cl - txt);
                            if (in[0] == L'*') { cw_str(out, L"**"); cw_app(out, txt, tlen); cw_str(out, L"**"); }
                            else if (in[0] == L'/') { cw_str(out, L"*"); cw_app(out, txt, tlen); cw_str(out, L"*"); }
                            else if (in[0] == L'-') { cw_str(out, L"~~"); cw_app(out, txt, tlen); cw_str(out, L"~~"); }
                            else { cw_str(out, L"<u>"); cw_app(out, txt, tlen); cw_str(out, L"</u>"); }
                            q = cl + 1;
                            continue;
                        }
                    }
                    /* Checkbox [ ] / [x] */
                    if (ilen == 1 && (in[0] == L' ' || in[0] == L'x' || in[0] == L'X')) {
                        cw_app(out, q, ilen + 2);
                        q = cl + 1;
                        continue;
                    }
                    /* URL link: [url label] or [label url] or [url] */
                    {
                        const wchar_t *u1 = wcsstr(in, L"http://");
                        const wchar_t *u2 = wcsstr(in, L"https://");
                        const wchar_t *url = (u1 && u1 < cl) ? u1 : ((u2 && u2 < cl) ? u2 : NULL);
                        if (url) {
                            const wchar_t *ue = url;
                            while (ue < cl && *ue != L' ' && *ue != L'\t') ue++;
                            if (url == in && ue == cl) {
                                cw_app(out, url, (size_t)(ue - url));
                            } else if (url == in) {
                                const wchar_t *lbl = ue;
                                while (lbl < cl && (*lbl == L' ' || *lbl == L'\t')) lbl++;
                                cw_str(out, L"[");
                                cw_app(out, lbl, (size_t)(cl - lbl));
                                cw_str(out, L"](");
                                cw_app(out, url, (size_t)(ue - url));
                                cw_str(out, L")");
                            } else {
                                const wchar_t *le = url;
                                while (le > in && (le[-1] == L' ' || le[-1] == L'\t')) le--;
                                cw_str(out, L"[");
                                cw_app(out, in, (size_t)(le - in));
                                cw_str(out, L"](");
                                cw_app(out, url, (size_t)(ue - url));
                                cw_str(out, L")");
                            }
                            q = cl + 1;
                            continue;
                        }
                    }
                    /* Local image token [./_assets/foo.png] -> ![](...) */
                    {
                        wchar_t tmp[MAX_PATH];
                        size_t clen = (ilen < MAX_PATH - 1) ? ilen : (MAX_PATH - 1);
                        memcpy(tmp, in, clen * sizeof(wchar_t));
                        tmp[clen] = L'\0';
                        if (is_image_token(tmp)) {
                            cw_str(out, L"![](");
                            cw_app(out, in, ilen);
                            cw_str(out, L")");
                            q = cl + 1;
                            continue;
                        }
                    }
                    /* Normal page link [Title] -> [[Title]] */
                    cw_str(out, L"[[");
                    cw_app(out, in, ilen);
                    cw_str(out, L"]]");
                    q = cl + 1;
                    continue;
                }
            }
        }
        cw_app(out, q, 1);
        q++;
    }
}

wchar_t *cs_convert_cosense_to_md(const wchar_t *text)
{
    ConvWBuf out = {0};
    const wchar_t *p = text ? text : L"";
    int line_no = 0;
    int in_code = 0;
    int code_indent = 0;

    while (*p || line_no == 0) {
        const wchar_t *eol = p;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;

        if (line_no == 0) {
            if (p < eol && *p != L'#') cw_str(&out, L"# ");
            cw_app(&out, p, (size_t)(eol - p));
        } else {
            const wchar_t *t = p;
            int indent = 0;
            while (t < eol && (*t == L' ' || *t == L'\t')) {
                indent++;
                t++;
            }

            if (in_code && t < eol && indent <= code_indent) {
                cw_str(&out, L"```\r\n");
                in_code = 0;
            }

            if (in_code) {
                /* Strip one level of code block indentation */
                const wchar_t *cs = p;
                int skip = code_indent + 1;
                while (skip > 0 && cs < eol && (*cs == L' ' || *cs == L'\t')) { cs++; skip--; }
                cw_app(&out, cs, (size_t)(eol - cs));
            } else if ((size_t)(eol - t) >= 5 && _wcsnicmp(t, L"code:", 5) == 0) {
                const wchar_t *fname = t + 5;
                const wchar_t *dot = NULL, *k;
                for (k = fname; k < eol; k++) if (*k == L'.') dot = k;
                in_code = 1;
                code_indent = indent;
                cw_str(&out, L"```");
                if (dot && dot + 1 < eol)
                    cw_app(&out, dot + 1, (size_t)(eol - (dot + 1)));
            } else if (indent == 0 && t < eol && t[0] == L'[' && eol > t + 4 && eol[-1] == L']' && t[1] == L'*') {
                /* Whole-line Cosense heading [*** Title] / [** Title] */
                const wchar_t *st = t + 1;
                int stars = 0;
                while (st < eol - 1 && *st == L'*') { st++; stars++; }
                if (stars >= 2 && st < eol - 1 && *st == L' ') {
                    cw_str(&out, (stars >= 3) ? L"# " : L"## ");
                    convert_cosense_inline_to_md(&out, st + 1, eol - 1);
                } else {
                    convert_cosense_inline_to_md(&out, p, eol);
                }
            } else if (indent > 0 && t < eol && !(*t == L'-' && t + 1 < eol && t[1] == L' ')) {
                int k;
                for (k = 1; k < indent; k++) cw_str(&out, L"  ");
                cw_str(&out, L"- ");
                convert_cosense_inline_to_md(&out, t, eol);
            } else {
                convert_cosense_inline_to_md(&out, p, eol);
            }
        }

        line_no++;
        if (*eol == L'\r' && eol[1] == L'\n') {
            cw_str(&out, L"\r\n");
            p = eol + 2;
        } else if (*eol == L'\r' || *eol == L'\n') {
            cw_str(&out, L"\r\n");
            p = eol + 1;
        } else {
            break;
        }
    }
    if (in_code) cw_str(&out, L"\r\n```");
    return out.data ? out.data : (wchar_t *)calloc(1, sizeof(wchar_t));
}

int cs_store_export_cosense_json(const CsStore *st, const wchar_t *json_path, int convert_md_to_cosense)
{
    FILE *fp = _wfopen(json_path, L"wb");
    int i;
    if (!fp) return 0;

    fprintf(fp, "{\n  \"pages\": [\n");
    for (i = 0; i < st->count; i++) {
        const CsPage *p = &st->pages[i];
        char *tu8 = wide_to_utf8(p->title, NULL);
        wchar_t *conv = convert_md_to_cosense ? cs_convert_md_to_cosense(p->body ? p->body : L"") : NULL;
        const wchar_t *s = conv ? conv : (p->body ? p->body : L"");
        int lno = 0;

        fprintf(fp, "    {\n      \"title\": ");
        json_write_escaped(fp, tu8 ? tu8 : "");
        free(tu8);
        fprintf(fp, ",\n      \"created\": %lld,\n      \"updated\": %lld,\n      \"lines\": [\n",
                (long long)p->created, (long long)p->updated);

        while (*s || lno == 0) {
            const wchar_t *eol = s;
            wchar_t *wline;
            char *lu8;
            size_t llen;
            while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
            llen = (size_t)(eol - s);
            wline = (wchar_t *)malloc((llen + 1) * sizeof(wchar_t));
            if (wline) {
                memcpy(wline, s, llen * sizeof(wchar_t));
                wline[llen] = L'\0';
                lu8 = wide_to_utf8(wline, NULL);
                free(wline);
                if (lno > 0) fprintf(fp, ",\n");
                fprintf(fp, "        ");
                json_write_escaped(fp, lu8 ? lu8 : "");
                free(lu8);
            }
            lno++;
            if (*eol == L'\r' && eol[1] == L'\n') s = eol + 2;
            else if (*eol == L'\r' || *eol == L'\n') s = eol + 1;
            else break;
        }
        free(conv);
        fprintf(fp, "\n      ]\n    }%s\n", (i + 1 < st->count) ? "," : "");
    }
    fprintf(fp, "  ]\n}\n");
    fclose(fp);
    return 1;
}

static void json_skip_ws(const char **pp)
{
    const char *p = *pp;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    *pp = p;
}

static char *json_parse_string(const char **pp)
{
    const char *p = *pp;
    size_t cap = 64, len = 0;
    char *out;

    json_skip_ws(&p);
    if (*p != '"') return NULL;
    p++;
    out = (char *)malloc(cap);
    if (!out) return NULL;

    while (*p && *p != '"') {
        if (len + 8 >= cap) {
            cap *= 2;
            char *no = (char *)realloc(out, cap);
            if (!no) { free(out); return NULL; }
            out = no;
        }
        if (*p == '\\' && p[1]) {
            p++;
            switch (*p) {
            case '"':  out[len++] = '"'; p++; break;
            case '\\': out[len++] = '\\'; p++; break;
            case '/':  out[len++] = '/'; p++; break;
            case 'b':  out[len++] = '\b'; p++; break;
            case 'f':  out[len++] = '\f'; p++; break;
            case 'n':  out[len++] = '\n'; p++; break;
            case 'r':  out[len++] = '\r'; p++; break;
            case 't':  out[len++] = '\t'; p++; break;
            case 'u': {
                unsigned int cp = 0;
                int k;
                p++;
                for (k = 0; k < 4 && *p; k++, p++) {
                    cp <<= 4;
                    if (*p >= '0' && *p <= '9') cp |= (unsigned int)(*p - '0');
                    else if (*p >= 'a' && *p <= 'f') cp |= (unsigned int)(*p - 'a' + 10);
                    else if (*p >= 'A' && *p <= 'F') cp |= (unsigned int)(*p - 'A' + 10);
                }
                if (cp < 0x80) {
                    out[len++] = (char)cp;
                } else if (cp < 0x800) {
                    out[len++] = (char)(0xC0 | (cp >> 6));
                    out[len++] = (char)(0x80 | (cp & 0x3F));
                } else {
                    out[len++] = (char)(0xE0 | (cp >> 12));
                    out[len++] = (char)(0x80 | ((cp >> 6) & 0x3F));
                    out[len++] = (char)(0x80 | (cp & 0x3F));
                }
                break;
            }
            default: out[len++] = *p++; break;
            }
        } else {
            out[len++] = *p++;
        }
    }
    if (*p == '"') p++;
    out[len] = '\0';
    *pp = p;
    return out;
}

static void json_skip_value(const char **pp);

static void json_skip_value(const char **pp)
{
    const char *p = *pp;
    json_skip_ws(&p);
    if (*p == '"') {
        char *s = json_parse_string(&p);
        free(s);
    } else if (*p == '{') {
        p++;
        json_skip_ws(&p);
        if (*p == '}') { p++; }
        else {
            while (*p) {
                char *k = json_parse_string(&p);
                free(k);
                json_skip_ws(&p);
                if (*p == ':') p++;
                json_skip_value(&p);
                json_skip_ws(&p);
                if (*p == ',') { p++; continue; }
                if (*p == '}') { p++; break; }
                break;
            }
        }
    } else if (*p == '[') {
        p++;
        json_skip_ws(&p);
        if (*p == ']') { p++; }
        else {
            while (*p) {
                json_skip_value(&p);
                json_skip_ws(&p);
                if (*p == ',') { p++; continue; }
                if (*p == ']') { p++; break; }
                break;
            }
        }
    } else {
        while (*p && *p != ',' && *p != '}' && *p != ']' && *p != ' ' && *p != '\r' && *p != '\n' && *p != '\t')
            p++;
    }
    *pp = p;
}

static int64_t json_parse_int64(const char **pp)
{
    const char *p = *pp;
    int64_t val = 0;
    int neg = 0;
    json_skip_ws(&p);
    if (*p == '-') { neg = 1; p++; }
    if (*p < '0' || *p > '9') {
        json_skip_value(pp);
        return 0;
    }
    while (*p >= '0' && *p <= '9') {
        val = val * 10 + (*p - '0');
        p++;
    }
    if (*p == '.') {
        p++;
        while (*p >= '0' && *p <= '9') p++;
    }
    if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-') p++;
        while (*p >= '0' && *p <= '9') p++;
    }
    *pp = p;
    return neg ? -val : val;
}

int cs_store_import_cosense_json_ex(CsStore *st, const wchar_t *json_path,
                                    int *imported_count, int *skipped_count,
                                    int convert_to_md,
                                    CsImportConflictFn on_conflict, void *user_data)
{
    HANDLE h;
    LARGE_INTEGER fsz;
    char *buf;
    DWORD rd = 0;
    const char *p;
    int cnt = 0;
    int skipped = 0;
    int parsed_ok = 0;
    int overwrite_all = 0;
    int skip_all = 0;
    int cancelled = 0;

    if (imported_count) *imported_count = 0;
    if (skipped_count) *skipped_count = 0;
    h = CreateFileW(json_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    if (!GetFileSizeEx(h, &fsz) || fsz.QuadPart <= 0 || fsz.QuadPart > (64LL << 20)) {
        CloseHandle(h);
        return 0;
    }
    buf = (char *)malloc((size_t)fsz.QuadPart + 1);
    if (!buf) { CloseHandle(h); return 0; }
    ReadFile(h, buf, (DWORD)fsz.QuadPart, &rd, NULL);
    buf[rd] = '\0';
    CloseHandle(h);

    p = strstr(buf, "\"pages\"");
    if (p) {
        p = strchr(p, '[');
        if (p) {
            parsed_ok = 1;
            p++;
            while (*p && !cancelled) {
                json_skip_ws(&p);
                if (*p == ']') break;
                if (*p != '{') { p++; continue; }
                p++;
                {
                    char *title_u8 = NULL;
                    char *lines_u8 = NULL;
                    size_t lcap = 0, llen = 0;
                    int64_t incoming_updated = 0;
                    while (*p) {
                        char *key;
                        json_skip_ws(&p);
                        if (*p == '}') { p++; break; }
                        key = json_parse_string(&p);
                        if (!key) break;
                        json_skip_ws(&p);
                        if (*p == ':') p++;
                        if (strcmp(key, "title") == 0) {
                            free(title_u8);
                            title_u8 = json_parse_string(&p);
                        } else if (strcmp(key, "updated") == 0) {
                            incoming_updated = json_parse_int64(&p);
                            if (incoming_updated > 100000000000LL)
                                incoming_updated /= 1000;
                        } else if (strcmp(key, "lines") == 0) {
                            json_skip_ws(&p);
                            if (*p == '[') {
                                int first_line = 1;
                                p++;
                                while (*p) {
                                    json_skip_ws(&p);
                                    if (*p == ']') { p++; break; }
                                    if (*p == '"') {
                                        char *ls = json_parse_string(&p);
                                        if (ls) {
                                            size_t sl = strlen(ls);
                                            if (llen + sl + 4 >= lcap) {
                                                lcap = (lcap ? lcap * 2 : 256) + sl;
                                                lines_u8 = (char *)realloc(lines_u8, lcap);
                                            }
                                            if (lines_u8) {
                                                if (!first_line) {
                                                    lines_u8[llen++] = '\r';
                                                    lines_u8[llen++] = '\n';
                                                }
                                                memcpy(lines_u8 + llen, ls, sl);
                                                llen += sl;
                                                lines_u8[llen] = '\0';
                                            }
                                            first_line = 0;
                                            free(ls);
                                        }
                                    } else {
                                        json_skip_value(&p);
                                    }
                                    json_skip_ws(&p);
                                    if (*p == ',') p++;
                                }
                            } else {
                                json_skip_value(&p);
                            }
                        } else {
                            json_skip_value(&p);
                        }
                        free(key);
                        json_skip_ws(&p);
                        if (*p == ',') p++;
                    }
                    if (title_u8 && title_u8[0]) {
                        wchar_t *wt = utf8_to_wide(title_u8, (int)strlen(title_u8));
                        wchar_t *wb = lines_u8 ? utf8_to_wide(lines_u8, (int)strlen(lines_u8)) : NULL;
                        if (wt) {
                            wchar_t *md_buf = NULL;
                            const wchar_t *final_body = wb;
                            int existing_idx;

                            if (wb && wb[0] && convert_to_md) {
                                md_buf = cs_convert_cosense_to_md(wb);
                                if (md_buf) final_body = md_buf;
                            }

                            existing_idx = cs_store_find(st, wt);
                            if (existing_idx >= 0) {
                                if (!final_body || !final_body[0]) {
                                    skipped++;
                                } else {
                                    wchar_t *norm = NULL;
                                    size_t nlen = 0;
                                    int same = 0;
                                    normalize_crlf(final_body, &norm, &nlen);
                                    if (norm && st->pages[existing_idx].body &&
                                        wcscmp(st->pages[existing_idx].body, norm) == 0) {
                                        same = 1;
                                    }
                                    free(norm);

                                    if (same) {
                                        skipped++;
                                    } else {
                                        int do_overwrite = 1;
                                        if (overwrite_all) {
                                            do_overwrite = 1;
                                        } else if (skip_all) {
                                            do_overwrite = 0;
                                        } else if (on_conflict) {
                                            CsImportConflictAction act = on_conflict(
                                                st->pages[existing_idx].title,
                                                st->pages[existing_idx].updated,
                                                incoming_updated,
                                                user_data);
                                            if (act == CS_IMPORT_OVERWRITE_ALL) {
                                                overwrite_all = 1;
                                                do_overwrite = 1;
                                            } else if (act == CS_IMPORT_SKIP_ALL) {
                                                skip_all = 1;
                                                do_overwrite = 0;
                                            } else if (act == CS_IMPORT_SKIP) {
                                                do_overwrite = 0;
                                            } else if (act == CS_IMPORT_CANCEL) {
                                                cancelled = 1;
                                                do_overwrite = 0;
                                            }
                                        }

                                        if (!cancelled) {
                                            if (do_overwrite) {
                                                cs_store_save_page(st, existing_idx, final_body);
                                                cnt++;
                                            } else {
                                                skipped++;
                                            }
                                        }
                                    }
                                }
                            } else {
                                int idx = cs_store_create_or_open(st, wt, L"");
                                if (idx >= 0) {
                                    if (final_body && final_body[0]) {
                                        cs_store_save_page(st, idx, final_body);
                                    }
                                    cnt++;
                                }
                            }
                            free(md_buf);
                        }
                        free(wt);
                        free(wb);
                    }
                    free(title_u8);
                    free(lines_u8);
                }
                json_skip_ws(&p);
                if (*p == ',') p++;
            }
        }
    }

    free(buf);
    if (imported_count) *imported_count = cnt;
    if (skipped_count) *skipped_count = skipped;
    return parsed_ok ? 1 : 0;
}

int cs_store_import_cosense_json(CsStore *st, const wchar_t *json_path, int *imported_count, int convert_to_md)
{
    return cs_store_import_cosense_json_ex(st, json_path, imported_count, NULL, convert_to_md, NULL, NULL);
}

/* -------------------------------------------------------------------------
 * Import single .md / .txt file & Export self-contained offline HTML (Android/browser)
 * ------------------------------------------------------------------------- */
int cs_store_import_text_file(CsStore *st, const wchar_t *file_path)
{
    HANDLE h;
    LARGE_INTEGER fsz;
    char *raw;
    DWORD rd = 0;
    wchar_t *wraw;
    const wchar_t *eol, *ls;
    wchar_t title[CS_MAX_TITLE];
    int idx;

    h = CreateFileW(file_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return -1;
    if (!GetFileSizeEx(h, &fsz) || fsz.QuadPart < 0 || fsz.QuadPart > (16LL << 20)) {
        CloseHandle(h);
        return -1;
    }
    raw = (char *)malloc((size_t)fsz.QuadPart + 1);
    if (!raw) { CloseHandle(h); return -1; }
    if (fsz.QuadPart > 0) ReadFile(h, raw, (DWORD)fsz.QuadPart, &rd, NULL);
    raw[rd] = '\0';
    CloseHandle(h);

    wraw = cs_decode_text_auto(raw, (size_t)rd);
    free(raw);
    if (!wraw) return -1;

    ls = wraw;
    while (*ls == L'\r' || *ls == L'\n') ls++;
    eol = ls;
    while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
    {
        const wchar_t *ts = ls;
        size_t tlen;
        while (ts < eol && *ts == L'#') ts++;
        if (ts > ls && ts < eol && (*ts == L' ' || *ts == L'\t')) {
            while (ts < eol && (*ts == L' ' || *ts == L'\t')) ts++;
        } else {
            ts = ls;
        }
        tlen = (size_t)(eol - ts);
        if (tlen > 0) {
            if (tlen >= CS_MAX_TITLE) tlen = CS_MAX_TITLE - 1;
            memcpy(title, ts, tlen * sizeof(wchar_t));
            title[tlen] = L'\0';
        } else {
            const wchar_t *base = wcsrchr(file_path, L'\\');
            const wchar_t *s2 = wcsrchr(file_path, L'/');
            const wchar_t *dot;
            if (s2 && (!base || s2 > base)) base = s2;
            base = base ? (base + 1) : file_path;
            wcsncpy(title, base, CS_MAX_TITLE - 1);
            title[CS_MAX_TITLE - 1] = L'\0';
            dot = wcsrchr(title, L'.');
            if (dot) *(wchar_t *)dot = L'\0';
        }
    }

    idx = cs_store_create_or_open(st, title, L"");
    if (idx >= 0)
        cs_store_save_page(st, idx, wraw);
    free(wraw);
    return idx;
}

/* -------------------------------------------------------------------------
 * Obsidian Vault Recursive Importer
 * ------------------------------------------------------------------------- */
typedef struct ObsAsset {
    wchar_t *full_path;
    wchar_t *rel_path;    /* Forward-slash relative path inside vault */
    wchar_t *base_name;   /* Filename only */
    wchar_t  copied_rel[MAX_PATH]; /* "./_assets/..." once copied */
} ObsAsset;

typedef struct ObsScan {
    wchar_t  **md_files;
    int        md_cnt;
    int        md_cap;
    ObsAsset  *assets;
    int        asset_cnt;
    int        asset_cap;
} ObsScan;

typedef struct ObsWBuf {
    wchar_t *data;
    size_t   len;
    size_t   cap;
} ObsWBuf;

static int obsw_append(ObsWBuf *b, const wchar_t *s, size_t n)
{
    if (n == 0) return 1;
    if (b->len + n + 1 > b->cap) {
        size_t ncap = b->cap ? b->cap * 2 : 4096;
        wchar_t *nd;
        while (ncap < b->len + n + 1) ncap *= 2;
        nd = (wchar_t *)realloc(b->data, ncap * sizeof(wchar_t));
        if (!nd) return 0;
        b->data = nd;
        b->cap = ncap;
    }
    memcpy(b->data + b->len, s, n * sizeof(wchar_t));
    b->len += n;
    b->data[b->len] = L'\0';
    return 1;
}

static int obsw_append_str(ObsWBuf *b, const wchar_t *s)
{
    return s ? obsw_append(b, s, wcslen(s)) : 1;
}

static int obs_is_img_ext(const wchar_t *name)
{
    const wchar_t *ext = wcsrchr(name, L'.');
    if (!ext) return 0;
    return (_wcsicmp(ext, L".png") == 0 || _wcsicmp(ext, L".jpg") == 0 ||
            _wcsicmp(ext, L".jpeg") == 0 || _wcsicmp(ext, L".webp") == 0 ||
            _wcsicmp(ext, L".bmp") == 0 || _wcsicmp(ext, L".gif") == 0);
}

static void obs_scan_dir(const wchar_t *dir, const wchar_t *rel_prefix, ObsScan *sc, int depth)
{
    wchar_t pat[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE hf;

    if (depth > 16) return;
    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*", dir);
    pat[MAX_PATH * 2 - 1] = L'\0';
    hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;

    do {
        wchar_t full[MAX_PATH * 2];
        wchar_t rel[MAX_PATH * 2];
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0)
            continue;
        /* Skip hidden folders/files such as .obsidian, .git, .trash */
        if (fd.cFileName[0] == L'.')
            continue;

        _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", dir, fd.cFileName);
        full[MAX_PATH * 2 - 1] = L'\0';
        if (rel_prefix && rel_prefix[0]) {
            _snwprintf(rel, MAX_PATH * 2 - 1, L"%ls/%ls", rel_prefix, fd.cFileName);
            rel[MAX_PATH * 2 - 1] = L'\0';
        } else {
            wcsncpy(rel, fd.cFileName, MAX_PATH * 2 - 1);
            rel[MAX_PATH * 2 - 1] = L'\0';
        }

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (_wcsicmp(fd.cFileName, L"node_modules") != 0)
                obs_scan_dir(full, rel, sc, depth + 1);
        } else {
            const wchar_t *ext = wcsrchr(fd.cFileName, L'.');
            if (ext && _wcsicmp(ext, L".md") == 0) {
                if (sc->md_cnt >= sc->md_cap) {
                    int ncap = sc->md_cap ? sc->md_cap * 2 : 64;
                    wchar_t **nl = (wchar_t **)realloc(sc->md_files, (size_t)ncap * sizeof(wchar_t *));
                    if (!nl) continue;
                    sc->md_files = nl;
                    sc->md_cap = ncap;
                }
                sc->md_files[sc->md_cnt] = _wcsdup(full);
                if (sc->md_files[sc->md_cnt]) sc->md_cnt++;
            } else if (obs_is_img_ext(fd.cFileName)) {
                if (sc->asset_cnt >= sc->asset_cap) {
                    int ncap = sc->asset_cap ? sc->asset_cap * 2 : 64;
                    ObsAsset *na = (ObsAsset *)realloc(sc->assets, (size_t)ncap * sizeof(ObsAsset));
                    if (!na) continue;
                    sc->assets = na;
                    sc->asset_cap = ncap;
                }
                {
                    ObsAsset *a = &sc->assets[sc->asset_cnt++];
                    memset(a, 0, sizeof(*a));
                    a->full_path = _wcsdup(full);
                    a->rel_path  = _wcsdup(rel);
                    a->base_name = _wcsdup(fd.cFileName);
                }
            }
        }
    } while (FindNextFileW(hf, &fd));

    FindClose(hf);
}

static void obs_scan_free(ObsScan *sc)
{
    int i;
    for (i = 0; i < sc->md_cnt; i++) free(sc->md_files[i]);
    free(sc->md_files);
    for (i = 0; i < sc->asset_cnt; i++) {
        free(sc->assets[i].full_path);
        free(sc->assets[i].rel_path);
        free(sc->assets[i].base_name);
    }
    free(sc->assets);
    memset(sc, 0, sizeof(*sc));
}

static void obs_url_decode(const wchar_t *src, wchar_t *dst, size_t cap)
{
    char utf8[MAX_PATH * 4];
    size_t u = 0;
    const wchar_t *p = src;
    wchar_t *w;
    int has_pct = 0;

    while (*p && u + 4 < sizeof(utf8)) {
        if (*p == L'%' && iswxdigit(p[1]) && iswxdigit(p[2])) {
            int hi = (p[1] <= L'9') ? (p[1] - L'0') : (towlower(p[1]) - L'a' + 10);
            int lo = (p[2] <= L'9') ? (p[2] - L'0') : (towlower(p[2]) - L'a' + 10);
            utf8[u++] = (char)((hi << 4) | lo);
            p += 3;
            has_pct = 1;
        } else if (*p < 0x80) {
            utf8[u++] = (char)*p++;
        } else {
            has_pct = 0;
            break;
        }
    }
    if (!has_pct) {
        wcsncpy(dst, src, cap - 1);
        dst[cap - 1] = L'\0';
        return;
    }
    utf8[u] = '\0';
    w = utf8_to_wide(utf8, (int)u);
    if (w) {
        wcsncpy(dst, w, cap - 1);
        dst[cap - 1] = L'\0';
        free(w);
    } else {
        wcsncpy(dst, src, cap - 1);
        dst[cap - 1] = L'\0';
    }
}

static const wchar_t *obs_resolve_and_copy_asset(
    CsStore *st, ObsScan *sc, const wchar_t *doc_name, const wchar_t *md_dir, const wchar_t *ref, int *copied_cnt)
{
    wchar_t decoded[MAX_PATH * 2];
    wchar_t norm[MAX_PATH * 2];
    const wchar_t *base;
    size_t i, o = 0;
    int k;

    if (!ref || !ref[0]) return NULL;
    obs_url_decode(ref, decoded, MAX_PATH * 2);

    /* Normalize slashes and strip leading "./" or "/" */
    {
        const wchar_t *s = decoded;
        while (*s == L' ' || *s == L'\t') s++;
        if (wcsncmp(s, L"./", 2) == 0 || wcsncmp(s, L".\\", 2) == 0) s += 2;
        while (*s == L'/' || *s == L'\\') s++;
        for (i = 0; s[i] && o + 1 < MAX_PATH * 2; i++)
            norm[o++] = (s[i] == L'\\') ? L'/' : s[i];
        while (o > 0 && (norm[o - 1] == L' ' || norm[o - 1] == L'\t')) o--;
        norm[o] = L'\0';
    }
    if (!norm[0]) return NULL;

    /* 1. Exact relative path match in vault */
    for (k = 0; k < sc->asset_cnt; k++) {
        if (sc->assets[k].rel_path && _wcsicmp(sc->assets[k].rel_path, norm) == 0) {
            if (!sc->assets[k].copied_rel[0]) {
                if (cs_store_copy_asset_file(st, doc_name, sc->assets[k].full_path, sc->assets[k].copied_rel, MAX_PATH)) {
                    if (copied_cnt) (*copied_cnt)++;
                }
            }
            return sc->assets[k].copied_rel[0] ? sc->assets[k].copied_rel : NULL;
        }
    }

    /* 2. Basename match in vault (Obsidian shortest-path resolution) */
    base = wcsrchr(norm, L'/');
    base = base ? (base + 1) : norm;
    for (k = 0; k < sc->asset_cnt; k++) {
        if (sc->assets[k].base_name && _wcsicmp(sc->assets[k].base_name, base) == 0) {
            if (!sc->assets[k].copied_rel[0]) {
                if (cs_store_copy_asset_file(st, doc_name, sc->assets[k].full_path, sc->assets[k].copied_rel, MAX_PATH)) {
                    if (copied_cnt) (*copied_cnt)++;
                }
            }
            return sc->assets[k].copied_rel[0] ? sc->assets[k].copied_rel : NULL;
        }
    }

    /* 3. Direct relative path from the note's directory */
    if (md_dir && md_dir[0]) {
        wchar_t cand[MAX_PATH * 2];
        static wchar_t tmp_rel[MAX_PATH];
        _snwprintf(cand, MAX_PATH * 2 - 1, L"%ls\\%ls", md_dir, decoded);
        cand[MAX_PATH * 2 - 1] = L'\0';
        for (i = 0; cand[i]; i++) if (cand[i] == L'/') cand[i] = L'\\';
        if (GetFileAttributesW(cand) != INVALID_FILE_ATTRIBUTES) {
            tmp_rel[0] = L'\0';
            if (cs_store_copy_asset_file(st, doc_name, cand, tmp_rel, MAX_PATH)) {
                if (copied_cnt) (*copied_cnt)++;
                return tmp_rel;
            }
        }
    }
    return NULL;
}

static void obs_append_tag_token(ObsWBuf *tags_buf, const wchar_t *s, size_t n)
{
    while (n > 0 && (*s == L' ' || *s == L'\t' || *s == L'"' || *s == L'\'' || *s == L'[' || *s == L'#')) { s++; n--; }
    while (n > 0 && (s[n - 1] == L' ' || s[n - 1] == L'\t' || s[n - 1] == L'"' || s[n - 1] == L'\'' || s[n - 1] == L']' || s[n - 1] == L',')) n--;
    if (n == 0) return;
    if (tags_buf->len > 0) obsw_append_str(tags_buf, L" ");
    obsw_append_str(tags_buf, L"#");
    obsw_append(tags_buf, s, n);
}

/* Strip leading YAML frontmatter and extract tags into tags_buf. Returns pointer after frontmatter. */
static const wchar_t *obs_parse_frontmatter(const wchar_t *text, ObsWBuf *tags_buf)
{
    const wchar_t *p = text;
    const wchar_t *line, *eol;
    int in_tags_list = 0;

    if (!(p[0] == L'-' && p[1] == L'-' && p[2] == L'-' &&
          (p[3] == L'\r' || p[3] == L'\n' || p[3] == L' ' || p[3] == L'\t')))
        return text;

    /* Advance past opening --- line */
    while (*p && *p != L'\n') p++;
    if (*p == L'\n') p++;

    line = p;
    while (*line) {
        eol = line;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
        {
            size_t llen = (size_t)(eol - line);
            /* Closing --- or ... */
            if (llen >= 3 &&
                ((line[0] == L'-' && line[1] == L'-' && line[2] == L'-') ||
                 (line[0] == L'.' && line[1] == L'.' && line[2] == L'.'))) {
                const wchar_t *after = eol;
                if (*after == L'\r') after++;
                if (*after == L'\n') after++;
                while (*after == L'\r' || *after == L'\n') after++;
                return after;
            }

            if (llen >= 5 && (_wcsnicmp(line, L"tags:", 5) == 0 || _wcsnicmp(line, L"tag:", 4) == 0)) {
                const wchar_t *v = wcschr(line, L':');
                if (v && v < eol) {
                    v++;
                    while (v < eol && (*v == L' ' || *v == L'\t')) v++;
                    if (v < eol) {
                        /* Inline tags: [a, b] or a, b */
                        const wchar_t *q = v;
                        in_tags_list = 0;
                        while (q < eol) {
                            const wchar_t *sep = q;
                            while (sep < eol && *sep != L',' && *sep != L' ' && *sep != L']') sep++;
                            obs_append_tag_token(tags_buf, q, (size_t)(sep - q));
                            q = (sep < eol) ? (sep + 1) : eol;
                        }
                    } else {
                        in_tags_list = 1;
                    }
                }
            } else if (in_tags_list) {
                const wchar_t *q = line;
                while (q < eol && (*q == L' ' || *q == L'\t')) q++;
                if (q < eol && *q == L'-' && (q + 1 == eol || q[1] == L' ' || q[1] == L'\t')) {
                    q++;
                    while (q < eol && (*q == L' ' || *q == L'\t')) q++;
                    obs_append_tag_token(tags_buf, q, (size_t)(eol - q));
                } else if (line < eol && *line != L' ' && *line != L'\t') {
                    in_tags_list = 0;
                }
            }
        }
        line = eol;
        if (*line == L'\r') line++;
        if (*line == L'\n') line++;
    }
    /* No closing --- found; treat original text as body */
    if (tags_buf->data) {
        tags_buf->len = 0;
        tags_buf->data[0] = L'\0';
    }
    return text;
}

static int obs_import_single_md(CsStore *st, ObsScan *sc, const wchar_t *rel_root,
                                const wchar_t *md_path, int *copied_assets)
{
    HANDLE h;
    LARGE_INTEGER fsz;
    char *raw;
    DWORD rd = 0;
    wchar_t *wraw = NULL, *wnorm = NULL;
    size_t wlen = 0;
    wchar_t title[CS_MAX_TITLE];
    wchar_t md_dir[MAX_PATH * 2];
    ObsWBuf tags = {0}, out = {0};
    const wchar_t *body_start, *p;
    int has_title_line = 0;
    int in_fence = 0;
    int idx = -1;

    h = CreateFileW(md_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    if (!GetFileSizeEx(h, &fsz) || fsz.QuadPart < 0 || fsz.QuadPart > (16LL << 20)) {
        CloseHandle(h);
        return 0;
    }
    raw = (char *)malloc((size_t)fsz.QuadPart + 1);
    if (!raw) { CloseHandle(h); return 0; }
    if (fsz.QuadPart > 0) ReadFile(h, raw, (DWORD)fsz.QuadPart, &rd, NULL);
    raw[rd] = '\0';
    CloseHandle(h);

    wraw = cs_decode_text_auto(raw, (size_t)rd);
    free(raw);
    if (!wraw) return 0;

    normalize_crlf(wraw, &wnorm, &wlen);
    free(wraw);
    if (!wnorm) return 0;

    /* Extract filename stem as Obsidian note title and parent directory */
    {
        const wchar_t *sep = wcsrchr(md_path, L'\\');
        const wchar_t *s2  = wcsrchr(md_path, L'/');
        const wchar_t *base, *dot;
        if (s2 && (!sep || s2 > sep)) sep = s2;
        if (sep) {
            size_t dlen = (size_t)(sep - md_path);
            if (dlen >= MAX_PATH * 2) dlen = MAX_PATH * 2 - 1;
            memcpy(md_dir, md_path, dlen * sizeof(wchar_t));
            md_dir[dlen] = L'\0';
            base = sep + 1;
        } else {
            md_dir[0] = L'\0';
            base = md_path;
        }
        wcsncpy(title, base, CS_MAX_TITLE - 1);
        title[CS_MAX_TITLE - 1] = L'\0';
        dot = wcsrchr(title, L'.');
        if (dot) *(wchar_t *)dot = L'\0';
        if (!title[0]) wcscpy(title, L"Untitled");

        /* Prefix with relative subfolder path (using '/') so left tree preserves folder hierarchy */
        if (rel_root && rel_root[0]) {
            size_t rlen = wcslen(rel_root);
            while (rlen > 0 && (rel_root[rlen - 1] == L'\\' || rel_root[rlen - 1] == L'/')) rlen--;
            if (rlen > 0 && _wcsnicmp(md_dir, rel_root, rlen) == 0 &&
                (md_dir[rlen] == L'\\' || md_dir[rlen] == L'/')) {
                const wchar_t *sub = md_dir + rlen + 1;
                if (sub[0]) {
                    wchar_t htitle[CS_MAX_TITLE];
                    size_t oi = 0, si;
                    for (si = 0; sub[si] && oi + 2 < CS_MAX_TITLE; si++)
                        htitle[oi++] = (sub[si] == L'\\') ? L'/' : sub[si];
                    if (oi > 0 && htitle[oi - 1] != L'/' && oi + 2 < CS_MAX_TITLE)
                        htitle[oi++] = L'/';
                    for (si = 0; title[si] && oi + 1 < CS_MAX_TITLE; si++)
                        htitle[oi++] = title[si];
                    htitle[oi] = L'\0';
                    wcsncpy(title, htitle, CS_MAX_TITLE - 1);
                    title[CS_MAX_TITLE - 1] = L'\0';
                }
            }
        }
    }

    body_start = obs_parse_frontmatter(wnorm, &tags);

    /* Check whether first line already matches the filename title */
    {
        const wchar_t *ls = body_start;
        const wchar_t *eol = ls;
        const wchar_t *ts;
        wchar_t first[CS_MAX_TITLE];
        size_t flen;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
        ts = ls;
        while (ts < eol && *ts == L'#') ts++;
        if (ts > ls && ts < eol && (*ts == L' ' || *ts == L'\t')) {
            while (ts < eol && (*ts == L' ' || *ts == L'\t')) ts++;
        } else {
            ts = ls;
        }
        flen = (size_t)(eol - ts);
        if (flen >= CS_MAX_TITLE) flen = CS_MAX_TITLE - 1;
        memcpy(first, ts, flen * sizeof(wchar_t));
        first[flen] = L'\0';
        while (flen > 0 && (first[flen - 1] == L' ' || first[flen - 1] == L'\t'))
            first[--flen] = L'\0';
        if (_wcsicmp(first, title) == 0)
            has_title_line = 1;
    }

    if (!has_title_line) {
        obsw_append_str(&out, L"# ");
        obsw_append_str(&out, title);
        obsw_append_str(&out, L"\r\n");
    }

    /* Line-by-line rewrite of Obsidian image embeds ![[img]] and ![alt](img) */
    p = body_start;
    while (*p) {
        const wchar_t *eol = p;
        const wchar_t *t = p;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
        while (t < eol && (*t == L' ' || *t == L'\t')) t++;

        if ((size_t)(eol - t) >= 3 && t[0] == L'`' && t[1] == L'`' && t[2] == L'`') {
            in_fence = !in_fence;
            obsw_append(&out, p, (size_t)(eol - p));
        } else if (in_fence) {
            obsw_append(&out, p, (size_t)(eol - p));
        } else {
            const wchar_t *q = p;
            while (q < eol) {
                /* Obsidian embed ![[target]] or ![[target|size]] */
                if (q[0] == L'!' && q + 2 < eol && q[1] == L'[' && q[2] == L'[') {
                    const wchar_t *cl = q + 3;
                    while (cl + 1 < eol && !(cl[0] == L']' && cl[1] == L']')) cl++;
                    if (cl + 1 < eol && cl > q + 3) {
                        const wchar_t *bar = q + 3;
                        wchar_t target[MAX_PATH * 2];
                        size_t tlen;
                        while (bar < cl && *bar != L'|' && *bar != L'#') bar++;
                        tlen = (size_t)(bar - (q + 3));
                        if (tlen >= MAX_PATH * 2) tlen = MAX_PATH * 2 - 1;
                        memcpy(target, q + 3, tlen * sizeof(wchar_t));
                        target[tlen] = L'\0';
                        if (obs_is_img_ext(target)) {
                            const wchar_t *asset_rel = obs_resolve_and_copy_asset(st, sc, title, md_dir, target, copied_assets);
                            if (asset_rel) {
                                obsw_append_str(&out, L"![");
                                obsw_append_str(&out, target);
                                obsw_append_str(&out, L"](");
                                obsw_append_str(&out, asset_rel);
                                obsw_append_str(&out, L")");
                                q = cl + 2;
                                continue;
                            }
                        } else {
                            /* Embedded note ![[Note]] -> clickable [[Note]] */
                            obsw_append(&out, q + 1, (size_t)((cl + 2) - (q + 1)));
                            q = cl + 2;
                            continue;
                        }
                    }
                }
                /* Standard Markdown image ![alt](path) */
                if (q[0] == L'!' && q + 1 < eol && q[1] == L'[') {
                    const wchar_t *cb = q + 2;
                    while (cb < eol && *cb != L']') cb++;
                    if (cb + 2 < eol && cb[1] == L'(') {
                        const wchar_t *cp = cb + 2;
                        while (cp < eol && *cp != L')') cp++;
                        if (cp < eol && cp > cb + 2) {
                            wchar_t imgp[MAX_PATH * 2];
                            size_t plen = (size_t)(cp - (cb + 2));
                            if (plen >= MAX_PATH * 2) plen = MAX_PATH * 2 - 1;
                            memcpy(imgp, cb + 2, plen * sizeof(wchar_t));
                            imgp[plen] = L'\0';
                            if (!is_url_token(imgp) &&
                                _wcsnicmp(imgp, L"./image/", 8) != 0 &&
                                _wcsnicmp(imgp, L"image/", 6) != 0 &&
                                _wcsnicmp(imgp, L"./_assets/", 10) != 0 &&
                                _wcsnicmp(imgp, L"_assets/", 8) != 0 &&
                                obs_is_img_ext(imgp)) {
                                const wchar_t *asset_rel = obs_resolve_and_copy_asset(st, sc, title, md_dir, imgp, copied_assets);
                                if (asset_rel) {
                                    obsw_append(&out, q, (size_t)((cb + 2) - q));
                                    obsw_append_str(&out, asset_rel);
                                    obsw_append_str(&out, L")");
                                    q = cp + 1;
                                    continue;
                                }
                            }
                        }
                    }
                }
                obsw_append(&out, q, 1);
                q++;
            }
        }

        if (*eol == L'\r' || *eol == L'\n') {
            obsw_append_str(&out, L"\r\n");
            p = eol;
            if (*p == L'\r') p++;
            if (*p == L'\n') p++;
        } else {
            p = eol;
        }
    }

    if (tags.len > 0) {
        if (out.len >= 2 && !(out.data[out.len - 2] == L'\r' && out.data[out.len - 1] == L'\n'))
            obsw_append_str(&out, L"\r\n");
        obsw_append_str(&out, L"\r\n");
        obsw_append(&out, tags.data, tags.len);
    }

    idx = cs_store_create_or_open(st, title, L"");
    if (idx >= 0)
        cs_store_save_page(st, idx, out.data ? out.data : L"");

    free(tags.data);
    free(out.data);
    free(wnorm);
    return (idx >= 0) ? 1 : 0;
}

int cs_store_import_obsidian_vault_ex(CsStore *st, const wchar_t *vault_dir, const wchar_t *sub_dir,
                                      int top_files_only, int *imported_pages, int *imported_assets)
{
    ObsScan sc;
    DWORD attr;
    int i, pages = 0, assets = 0;
    const wchar_t *target_root = (sub_dir && sub_dir[0]) ? sub_dir : vault_dir;
    size_t trlen;

    if (imported_pages) *imported_pages = 0;
    if (imported_assets) *imported_assets = 0;
    if (!st || !vault_dir || !vault_dir[0]) return 0;

    attr = GetFileAttributesW(vault_dir);
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY))
        return 0;

    trlen = wcslen(target_root);
    while (trlen > 0 && (target_root[trlen - 1] == L'\\' || target_root[trlen - 1] == L'/')) trlen--;

    memset(&sc, 0, sizeof(sc));
    obs_scan_dir(vault_dir, L"", &sc, 0);

    for (i = 0; i < sc.md_cnt; i++) {
        const wchar_t *mp = sc.md_files[i];
        if (!mp) continue;
        if (_wcsnicmp(mp, target_root, trlen) != 0 || (mp[trlen] != L'\\' && mp[trlen] != L'/'))
            continue;
        if (top_files_only) {
            const wchar_t *rest = mp + trlen + 1;
            if (wcschr(rest, L'\\') != NULL || wcschr(rest, L'/') != NULL)
                continue;
        }
        if (obs_import_single_md(st, &sc, target_root, mp, &assets))
            pages++;
    }

    obs_scan_free(&sc);
    if (pages > 0)
        cs_store_rebuild_backlinks(st);

    if (imported_pages) *imported_pages = pages;
    if (imported_assets) *imported_assets = assets;
    return (pages > 0) ? 1 : 0;
}

int cs_store_import_obsidian_vault(CsStore *st, const wchar_t *vault_dir, int *imported_pages, int *imported_assets)
{
    return cs_store_import_obsidian_vault_ex(st, vault_dir, NULL, 0, imported_pages, imported_assets);
}

static void write_base64(FILE *fp, const uint8_t *data, size_t len)
{
    static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t i;
    for (i = 0; i < len; i += 3) {
        uint32_t v = ((uint32_t)data[i] << 16) |
                     ((i + 1 < len) ? ((uint32_t)data[i + 1] << 8) : 0u) |
                     ((i + 2 < len) ? (uint32_t)data[i + 2] : 0u);
        fputc(b64[(v >> 18) & 63], fp);
        fputc(b64[(v >> 12) & 63], fp);
        fputc((i + 1 < len) ? b64[(v >> 6) & 63] : '=', fp);
        fputc((i + 2 < len) ? b64[v & 63] : '=', fp);
    }
}

static void export_html_assets_dir(FILE *fp, const wchar_t *dir_path, const char *rel_prefix, int *first, int depth)
{
    wchar_t pat[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE hf;
    if (depth > 4) return;
    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*.*", dir_path);
    pat[MAX_PATH * 2 - 1] = L'\0';
    hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;
    do {
        wchar_t full[MAX_PATH * 2];
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", dir_path, fd.cFileName);
        full[MAX_PATH * 2 - 1] = L'\0';
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            char *du8 = wide_to_utf8(fd.cFileName, NULL);
            if (du8) {
                char subpref[MAX_PATH * 3];
                snprintf(subpref, sizeof(subpref), "%s/%s", rel_prefix, du8);
                export_html_assets_dir(fp, full, subpref, first, depth + 1);
                free(du8);
            }
            continue;
        }
        {
            const wchar_t *ext = wcsrchr(fd.cFileName, L'.');
            const char *mime = NULL;
            HANDLE h;
            LARGE_INTEGER fsz;
            uint8_t *raw;
            DWORD rd = 0;
            char *nu8;
            if (!ext) continue;
            if (_wcsicmp(ext, L".png") == 0) mime = "image/png";
            else if (_wcsicmp(ext, L".jpg") == 0 || _wcsicmp(ext, L".jpeg") == 0) mime = "image/jpeg";
            else if (_wcsicmp(ext, L".gif") == 0) mime = "image/gif";
            else if (_wcsicmp(ext, L".webp") == 0) mime = "image/webp";
            else continue;

            h = CreateFileW(full, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
            if (h == INVALID_HANDLE_VALUE) continue;
            if (!GetFileSizeEx(h, &fsz) || fsz.QuadPart <= 0 || fsz.QuadPart > (4LL << 20)) {
                CloseHandle(h);
                continue;
            }
            raw = (uint8_t *)malloc((size_t)fsz.QuadPart);
            if (!raw) { CloseHandle(h); continue; }
            ReadFile(h, raw, (DWORD)fsz.QuadPart, &rd, NULL);
            CloseHandle(h);

            nu8 = wide_to_utf8(fd.cFileName, NULL);
            if (nu8 && rd > 0) {
                char key[MAX_PATH * 3];
                snprintf(key, sizeof(key), "%s/%s", rel_prefix, nu8);
                if (!(*first)) fputc(',', fp);
                json_write_escaped(fp, key);
                fprintf(fp, ":\"data:%s;base64,", mime);
                write_base64(fp, raw, rd);
                fputc('"', fp);
                *first = 0;
            }
            free(nu8);
            free(raw);
        }
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
}

static void export_html_assets_map(FILE *fp, const CsStore *st)
{
    wchar_t legacy[MAX_PATH * 2];
    int first = 1;
    fputs("const ASSETS={", fp);
    export_html_assets_dir(fp, st->assets_dir, "image", &first, 0);
    _snwprintf(legacy, MAX_PATH * 2 - 1, L"%ls\\_assets", st->notes_dir);
    legacy[MAX_PATH * 2 - 1] = L'\0';
    export_html_assets_dir(fp, legacy, "_assets", &first, 0);
    fputs("};\n", fp);
}

int cs_store_export_html(const CsStore *st, const wchar_t *html_path)
{
    FILE *fp = _wfopen(html_path, L"wb");
    int i;
    if (!fp) return 0;

    fputs(
        "<!DOCTYPE html><html lang=\"ja\"><head><meta charset=\"UTF-8\">"
        "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
        "<title>HopNote Portable</title>"
        "<style>"
        ":root{--bg:#f2f4f7;--panel:#fff;--card:#fff;--bd:#d6dce4;--tx:#242830;--dim:#6e7686;--lnk:#206cd0;--miss:#c85648;--code:#eef1f6;--h1:#d4f2e0;--h1t:#1c683e;--h2:#dae8fc;--h2t:#205298}"
        "body.dark{--bg:#181a20;--panel:#1e2129;--card:#262a34;--bd:#3e4454;--tx:#e6eaf2;--dim:#969eae;--lnk:#66b2ff;--miss:#e08470;--code:#12141a;--h1:#2c6e50;--h1t:#e1faec;--h2:#345684;--h2t:#e1eeff}"
        "*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--tx);font:15px/1.6 system-ui,-apple-system,sans-serif}"
        "header{position:sticky;top:0;z-index:10;display:flex;flex-wrap:wrap;gap:6px;padding:8px 10px;background:var(--panel);border-bottom:1px solid var(--bd)}"
        "header input{flex:1;min-width:140px;padding:6px 10px;border:1px solid var(--bd);border-radius:6px;background:var(--bg);color:var(--tx);font-size:14px}"
        "button{padding:6px 10px;border:1px solid var(--bd);border-radius:6px;background:var(--card);color:var(--tx);cursor:pointer;font-size:13px}"
        "button.pri{background:var(--lnk);color:#fff;border-color:var(--lnk)}"
        "main{max-width:980px;margin:0 auto;padding:12px}"
        ".grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(165px,1fr));gap:10px}"
        ".card{background:var(--card);border:1px solid var(--bd);border-radius:8px;padding:10px;cursor:pointer;min-height:110px;display:flex;flex-direction:column;justify-content:space-between}"
        ".card.pin{border-top:4px solid #38a86c}.card.mod{border-left:4px solid var(--lnk)}.card h3{margin:0 0 6px;font-size:14px;word-break:break-word}.card p{margin:0;font-size:12px;color:var(--dim);overflow:hidden;display:-webkit-box;-webkit-line-clamp:3;-webkit-box-orient:vertical}"
        ".page{background:var(--card);border:1px solid var(--bd);border-radius:8px;padding:16px}"
        ".page h1{margin:0 0 12px;padding-bottom:8px;border-bottom:1px solid var(--bd);font-size:22px}"
        ".line{margin:2px 0;word-break:break-word}.bul{position:relative}.bul::before{content:'\\2022';position:absolute;left:-14px;color:var(--dim)}"
        ".qt{border-left:3px solid var(--bd);padding-left:10px;color:var(--dim)}"
        "pre{background:var(--code);padding:10px;border-radius:6px;overflow-x:auto;font:13px/1.45 monospace;margin:6px 0}"
        "code{background:var(--code);padding:1px 4px;border-radius:4px;font-family:monospace}"
        "a.lnk{color:var(--lnk);text-decoration:none;cursor:pointer}a.lnk.miss{color:var(--miss)}"
        "textarea{width:100%;min-height:55vh;padding:12px;border:1px solid var(--bd);border-radius:8px;background:var(--card);color:var(--tx);font:15px/1.6 system-ui,monospace}"
        ".hops{margin-top:16px}.hop-row{display:flex;flex-wrap:wrap;gap:8px;margin-bottom:10px}"
        ".badge{min-width:110px;padding:8px 10px;border-radius:8px;font-weight:700;font-size:13px;display:flex;align-items:center;cursor:pointer}"
        ".badge.h1{background:var(--h1);color:var(--h1t)}.badge.h2{background:var(--h2);color:var(--h2t)}"
        ".hcard{width:165px;min-height:76px;padding:8px;border-radius:8px;background:var(--card);border:1px solid var(--bd);cursor:pointer}"
        ".hcard b{display:block;font-size:13px;margin-bottom:4px}.hcard span{font-size:11px;color:var(--dim)}"
        ".bar{display:flex;gap:8px;margin-bottom:10px;flex-wrap:wrap;align-items:center}"
        "</style></head><body>"
        "<header>"
        "<button onclick=\"showHome()\">ホーム</button>"
        "<input id=\"q\" placeholder=\"検索 / 新規ページ名...\" oninput=\"renderHome()\" onkeydown=\"if(event.key==='Enter')openOrNew(this.value)\">"
        "<button class=\"pri\" onclick=\"newPage()\">+ 新規</button>"
        "<button id=\"expBtn\" onclick=\"exportJson(false)\">差分JSON書出 (0)</button>"
        "<button onclick=\"exportJson(true)\">全件JSON書出</button>"
        "<button onclick=\"toggleTheme()\">明/暗</button>"
        "</header><main id=\"app\"></main><script>\nconst INIT_PAGES=", fp);

    fputc('[', fp);
    for (i = 0; i < st->count; i++) {
        const CsPage *p = &st->pages[i];
        char *tu8 = wide_to_utf8(p->title, NULL);
        char *bu8 = wide_to_utf8(p->body ? p->body : L"", NULL);
        if (i > 0) fputc(',', fp);
        fputs("{\"title\":", fp);
        json_write_escaped(fp, tu8 ? tu8 : "");
        fputs(",\"body\":", fp);
        json_write_escaped(fp, bu8 ? bu8 : "");
        fprintf(fp, ",\"pinned\":%d,\"updated\":%lld}", p->pinned ? 1 : 0, (long long)p->updated);
        free(tu8);
        free(bu8);
    }
    fputs("];\n", fp);
    export_html_assets_map(fp, st);

    fputs(
        "const STORE_KEY='hopnote_portable_diff_v2';"
        "const INIT_MAP=new Map();INIT_PAGES.forEach(p=>INIT_MAP.set(p.title.toLowerCase(),p));"
        "let dirtyMap=new Map();let pages=[];let curTitle=null;let editing=false;let isNewDraft=false;"
        "function resolveAsset(p){const k=(p||'').replace(/^\\.\\//,'').replace(/\\\\/g,'/');return ASSETS[k]||p;}"
        "function updateExpBtn(){const b=document.getElementById('expBtn');if(b)b.textContent='差分JSON書出 ('+dirtyMap.size+')';}"
        "function saveDirty(){localStorage.setItem(STORE_KEY,JSON.stringify(Array.from(dirtyMap.values())));updateExpBtn();}"
        "function loadPages(){const map=new Map();INIT_PAGES.forEach(p=>map.set(p.title.toLowerCase(),{...p}));dirtyMap=new Map();"
        "try{const saved=JSON.parse(localStorage.getItem(STORE_KEY)||'[]');saved.forEach(p=>{if(!p||!p.title)return;const k=p.title.toLowerCase();const initP=INIT_MAP.get(k);if(!initP||(p.updated||0)>(initP.updated||0)){dirtyMap.set(k,p);map.set(k,p);}});}catch(e){}"
        "pages=Array.from(map.values());saveDirty();}"
        "function findPage(t){return pages.find(p=>p.title.toLowerCase()===t.toLowerCase());}"
        "function extractLinks(p){const set=new Set();const lines=(p.body||'').split(/\\r?\\n/);let fence=false;"
        "for(let i=1;i<lines.length;i++){const l=lines[i];if(/^\\s*```/.test(l)){fence=!fence;continue;}if(fence)continue;"
        "let m;const r1=/\\[\\[([^\\]|]+)(?:\\|[^\\]]+)?\\]\\]/g;while((m=r1.exec(l)))set.add(m[1].trim());"
        "const r2=/\\[([^\\[\\]]+)\\]/g;while((m=r2.exec(l))){const s=m[1].trim();if(s===' '||s==='x'||s==='X')continue;if(/^[*\\/\\-_]+\\s/.test(s))continue;if(/^https?:\\/\\//.test(s)||/^\\.?\\/?(?:image|_assets)\\//.test(s))continue;set.add(s);}"
        "const r3=/(?:^|\\s)#([^\\s#\\[\\]]+)/g;while((m=r3.exec(l)))set.add(m[1].trim());}"
        "set.delete(p.title);return Array.from(set);}"
        "function esc(s){return s.replace(/[&<>\"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','\"':'&quot;',\"'\":'&#39;'}[c]));}"
        "function fmtInline(s){return esc(s)"
        ".replace(/!\\[([^\\]]*)\\]\\(([^)]+)\\)/g,(_,alt,u)=>`<img src=\"${resolveAsset(u)}\" alt=\"${alt}\" style=\"max-width:100%;max-height:360px;border-radius:6px;margin:6px 0;display:block\">`)"
        ".replace(/\\[(\\.?\\/?(?:image|_assets)\\/[^\\]]+)\\]/g,(_,u)=>`<img src=\"${resolveAsset(u)}\" style=\"max-width:100%;max-height:360px;border-radius:6px;margin:6px 0;display:block\">`)"
        ".replace(/`([^`]+)`/g,'<code>$1</code>')"
        ".replace(/\\*\\*([^*]+)\\*\\*/g,'<b>$1</b>')"
        ".replace(/~~([^~]+)~~/g,'<s>$1</s>')"
        ".replace(/\\[\\[([^\\]|]+)(?:\\|([^\\]]+))?\\]\\]/g,(_,t,a)=>`<a class=\"lnk ${findPage(t)?'':'miss'}\" onclick=\"openPage('${esc(t)}')\">${a||t}</a>`)"
        ".replace(/\\[(\\*+)\\s+([^\\]]+)\\]/g,(_,st,tx)=>st.length>=3?`<b style=\"font-size:1.3em\">${tx}</b>`:st.length===2?`<b style=\"font-size:1.15em\">${tx}</b>`:`<b>${tx}</b>`)"
        ".replace(/\\[\\/\\s+([^\\]]+)\\]/g,'<i>$1</i>').replace(/\\[-\\s+([^\\]]+)\\]/g,'<s>$1</s>').replace(/\\[_\\s+([^\\]]+)\\]/g,'<u>$1</u>')"
        ".replace(/\\[(https?:\\/\\/[^\\]]+)\\]/g,'<a class=\"lnk\" href=\"$1\" target=\"_blank\">$1</a>')"
        ".replace(/\\[([^\\]]+)\\]/g,(_,t)=>(t===' '||t==='x'||t==='X')?`[${t}]`:`<a class=\"lnk ${findPage(t)?'':'miss'}\" onclick=\"openPage('${esc(t)}')\">${t}</a>`)"
        ".replace(/(^|\\s)#([^\\s#\\[\\]]+)/g,(_,sp,t)=>`${sp}<a class=\"lnk ${findPage(t)?'':'miss'}\" onclick=\"openPage('${esc(t)}')\">#${t}</a>`);}"
        "function renderBody(body){const lines=(body||'').split(/\\r?\\n/);let html='',fence=false,code='',inCode=false,ci=0;"
        "for(let i=1;i<lines.length;i++){const l=lines[i];const ind=l.match(/^(\\s*)/)[1].length;const tr=l.trim();"
        "if(/^```/.test(tr)){if(fence){html+=`<pre>${esc(code)}</pre>`;code='';fence=false;}else{fence=true;}continue;}"
        "if(fence){code+=l+'\\n';continue;}"
        "if(inCode&&tr&&ind<=ci){html+=`<pre>${esc(code)}</pre>`;code='';inCode=false;}"
        "if(!inCode&&/^code:/i.test(tr)){inCode=true;ci=ind;code=tr+'\\n';continue;}"
        "if(inCode){code+=l+'\\n';continue;}"
        "if(!tr){html+='<div style=\"height:8px\"></div>';continue;}"
        "if(/^###\\s+/.test(tr))html+=`<h3>${fmtInline(tr.slice(4))}</h3>`;"
        "else if(/^##\\s+/.test(tr))html+=`<h2>${fmtInline(tr.slice(3))}</h2>`;"
        "else if(/^#\\s+/.test(tr))html+=`<h1>${fmtInline(tr.slice(2))}</h1>`;"
        "else if(/^>\\s?/.test(tr))html+=`<div class=\"line qt\" style=\"margin-left:${ind*14}px\">${fmtInline(tr.replace(/^>\\s?/,''))}</div>`;"
        "else if(/^[-*]\\s+\\[([ xX])\\]\\s+/.test(tr)){const m=tr.match(/^[-*]\\s+\\[([ xX])\\]\\s+(.*)/);html+=`<div class=\"line\" style=\"margin-left:${ind*14}px\">${m[1]===' '?'&#9744;':'&#9745;'} ${fmtInline(m[2])}</div>`;}"
        "else if(/^[-*]\\s+/.test(tr))html+=`<div class=\"line bul\" style=\"margin-left:${(ind+1)*16}px\">${fmtInline(tr.slice(2))}</div>`;"
        "else if(ind>0)html+=`<div class=\"line bul\" style=\"margin-left:${ind*16}px\">${fmtInline(tr)}</div>`;"
        "else html+=`<div class=\"line\">${fmtInline(tr)}</div>`;}"
        "if(code)html+=`<pre>${esc(code)}</pre>`;return html;}"
        "function renderHops(p){const links=extractLinks(p);const seen=new Set([p.title.toLowerCase()]);const h1=[];"
        "links.forEach(l=>{const t=findPage(l);if(t&&!seen.has(t.title.toLowerCase())){h1.push(t);seen.add(t.title.toLowerCase());}});"
        "pages.forEach(o=>{if(!seen.has(o.title.toLowerCase())&&extractLinks(o).some(x=>x.toLowerCase()===p.title.toLowerCase())){h1.push(o);seen.add(o.title.toLowerCase());}});"
        "let out='<div class=\"hops\">';"
        "if(h1.length){out+='<div class=\"hop-row\"><div class=\"badge h1\">Links (1-hop)</div>'+h1.map(c=>`<div class=\"hcard\" onclick=\"openPage('${esc(c.title)}')\"><b>${esc(c.title)}</b><span>${esc((c.body||'').split(/\\r?\\n/).slice(1).join(' ').slice(0,60))}</span></div>`).join('')+'</div>';}"
        "links.forEach(hub=>{const h2=[];pages.forEach(o=>{if(!seen.has(o.title.toLowerCase())&&extractLinks(o).some(x=>x.toLowerCase()===hub.toLowerCase()))h2.push(o);});"
        "if(h2.length){out+=`<div class=\"hop-row\"><div class=\"badge h2\" onclick=\"openPage('${esc(hub)}')\">2-hop: ${esc(hub)}</div>`+h2.map(c=>`<div class=\"hcard\" onclick=\"openPage('${esc(c.title)}')\"><b>${esc(c.title)}</b><span>${esc((c.body||'').split(/\\r?\\n/).slice(1).join(' ').slice(0,60))}</span></div>`).join('')+'</div>';}});"
        "return out+'</div>';}"
        "function showHome(){curTitle=null;editing=false;isNewDraft=false;renderHome();}"
        "function renderHome(){const q=(document.getElementById('q').value||'').trim().toLowerCase().split(/\\s+/).filter(Boolean);"
        "const list=pages.filter(p=>q.every(k=>p.title.toLowerCase().includes(k)||(p.body||'').toLowerCase().includes(k)))"
        ".sort((a,b)=>(b.pinned-a.pinned)||(b.updated-a.updated));"
        "document.getElementById('app').innerHTML='<div class=\"grid\">'+list.map(p=>`<div class=\"card ${p.pinned?'pin':''} ${dirtyMap.has(p.title.toLowerCase())?'mod':''}\" onclick=\"openPage('${esc(p.title)}')\"><h3>${esc(p.title)}</h3><p>${esc((p.body||'').split(/\\r?\\n/).slice(1).join(' ').slice(0,100))}</p></div>`).join('')+'</div>';}"
        "function openPage(t){let p=findPage(t);if(!p){isNewDraft=true;curTitle=t;editing=true;}else{isNewDraft=false;curTitle=p.title;editing=false;}renderPage();}"
        "function openOrNew(v){v=(v||'').trim();if(v)openPage(v);}"
        "function newPage(){const t=prompt('ページタイトル',new Date().toISOString().slice(0,16).replace('T',' '));if(t&&t.trim())openPage(t.trim());}"
        "function cancelEdit(){if(isNewDraft){showHome();}else{editing=false;renderPage();}}"
        "function renderPage(){const p=isNewDraft?{title:curTitle,body:curTitle+'\\n',pinned:0,updated:Math.floor(Date.now()/1000)}:findPage(curTitle);if(!p){showHome();return;}"
        "if(editing){document.getElementById('app').innerHTML=`<div class=\"bar\"><button class=\"pri\" onclick=\"saveEdit()\">保存して閲覧</button><button onclick=\"cancelEdit()\">キャンセル</button></div><textarea id=\"ed\">${esc(p.body||'')}</textarea>`+renderHops(p);}"
        "else{document.getElementById('app').innerHTML=`<div class=\"bar\"><button class=\"pri\" onclick=\"editing=true;renderPage()\">編集</button><button onclick=\"showHome()\">一覧へ</button></div><div class=\"page\"><h1>${esc(p.title)}</h1>${renderBody(p.body||'')}</div>`+renderHops(p);}}"
        "function saveEdit(){const val=document.getElementById('ed').value;let p=isNewDraft?null:findPage(curTitle);const oldKey=p?p.title.toLowerCase():null;"
        "const baseTitle=p?p.title:curTitle;const first=(val.split(/\\r?\\n/)[0]||baseTitle).replace(/^#+\\s+/,'').trim()||baseTitle;"
        "if(!p){p={title:first,body:val,pinned:0,updated:Math.floor(Date.now()/1000)};pages.push(p);}else{p.title=first;p.body=val;p.updated=Math.floor(Date.now()/1000);}"
        "const newKey=p.title.toLowerCase();if(oldKey&&oldKey!==newKey)dirtyMap.delete(oldKey);dirtyMap.set(newKey,p);curTitle=p.title;isNewDraft=false;saveDirty();editing=false;renderPage();}"
        "function exportJson(all){const list=all?pages:Array.from(dirtyMap.values());if(!list.length){alert(all?'書き出すページがありません。':'変更・新規作成されたページはありません。');return;}"
        "const data={pages:list.map(p=>({title:p.title,updated:p.updated,lines:(p.body||'').split(/\\r?\\n/)}))};"
        "const blob=new Blob([JSON.stringify(data,null,2)],{type:'application/json'});const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download=all?'hopnote-mobile-all.json':'hopnote-mobile-diff.json';a.click();}"
        "function toggleTheme(){document.body.classList.toggle('dark');localStorage.setItem('cs_dark',document.body.classList.contains('dark')?'1':'0');}"
        "if(localStorage.getItem('cs_dark')==='1')document.body.classList.add('dark');loadPages();renderHome();"
        "</script></body></html>", fp);

    fclose(fp);
    return 1;
}

/* -------------------------------------------------------------------------
 * Extract [link], [[link]], or #tag under caret position in editor text
 * ------------------------------------------------------------------------- */
static inline wchar_t fast_wlower(wchar_t c)
{
    if (c >= L'A' && c <= L'Z') return (wchar_t)(c + 32);
    return (c < 128) ? c : towlower(c);
}

static const wchar_t *fast_find_in_range(
    const wchar_t *hay, const wchar_t *hay_end,
    const wchar_t *needle, size_t nlen, int case_sensitive)
{
    const wchar_t *limit;
    wchar_t n0;
    if (nlen == 0 || !hay || hay + nlen > hay_end) return NULL;
    limit = hay_end - nlen;
    n0 = needle[0];

    if (case_sensitive) {
        const wchar_t *p = hay;
        while (p <= limit) {
            if (*p == n0 && (nlen == 1 || memcmp(p + 1, needle + 1, (nlen - 1) * sizeof(wchar_t)) == 0))
                return p;
            p++;
        }
    } else {
        /* needle is already lowercased */
        wchar_t n0_up = (n0 >= L'a' && n0 <= L'z') ? (wchar_t)(n0 - 32) : towupper(n0);
        const wchar_t *p = hay;
        while (p <= limit) {
            wchar_t c = *p;
            if (c == n0 || c == n0_up) {
                size_t j;
                for (j = 1; j < nlen; j++) {
                    if (fast_wlower(p[j]) != needle[j]) break;
                }
                if (j == nlen) return p;
            }
            p++;
        }
    }
    return NULL;
}

int cs_store_grep(const CsStore *st, const wchar_t *query, int case_sensitive,
                  CsGrepHit *out_hits, int max_hits, int *total_matches)
{
    wchar_t terms[8][128];
    size_t  tlens[8];
    int     tcnt = 0;
    int     pi, written = 0, total = 0;

    if (total_matches) *total_matches = 0;
    if (!st || !query || !query[0]) return 0;

    /* Split query into whitespace-separated AND terms */
    {
        const wchar_t *p = query;
        while (*p && tcnt < 8) {
            size_t n = 0;
            while (*p == L' ' || *p == L'\t' || *p == L'\u3000') p++;
            if (!*p) break;
            while (*p && *p != L' ' && *p != L'\t' && *p != L'\u3000' && n + 1 < 128) {
                terms[tcnt][n++] = case_sensitive ? *p : fast_wlower(*p);
                p++;
            }
            terms[tcnt][n] = L'\0';
            tlens[tcnt] = n;
            if (n > 0) tcnt++;
        }
    }
    if (tcnt == 0) return 0;

    for (pi = 0; pi < st->count; pi++) {
        const CsPage *pg = &st->pages[pi];
        const wchar_t *body = pg->body;
        const wchar_t *body_end;
        const wchar_t *scan;
        const wchar_t *line_cursor;
        int line_no = 1;

        if (!body || pg->body_len == 0) continue;
        body_end = body + pg->body_len;

        /* Fast page-level pre-check: all terms must exist somewhere in page */
        {
            int ti, ok = 1;
            for (ti = 0; ti < tcnt; ti++) {
                if (!fast_find_in_range(body, body_end, terms[ti], tlens[ti], case_sensitive)) {
                    ok = 0;
                    break;
                }
            }
            if (!ok) continue;
        }

        /* Jump directly from match to match using term 0 */
        scan = body;
        line_cursor = body;
        while (scan < body_end) {
            const wchar_t *m = fast_find_in_range(scan, body_end, terms[0], tlens[0], case_sensitive);
            const wchar_t *ls, *le;
            int ti, all_ok = 1;
            if (!m) break;

            /* Find line boundaries around m */
            ls = m;
            while (ls > body && ls[-1] != L'\n' && ls[-1] != L'\r') ls--;
            le = m + tlens[0];
            while (le < body_end && *le != L'\n' && *le != L'\r') le++;

            /* Advance line_no up to ls */
            while (line_cursor < ls) {
                if (*line_cursor == L'\n') line_no++;
                line_cursor++;
            }

            /* Check remaining AND terms on the same line */
            for (ti = 1; ti < tcnt; ti++) {
                if (!fast_find_in_range(ls, le, terms[ti], tlens[ti], case_sensitive)) {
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

            /* Continue scanning from next line */
            scan = le;
            if (scan < body_end && *scan == L'\r') scan++;
            if (scan < body_end && *scan == L'\n') scan++;
        }
    }

    if (total_matches) *total_matches = total;
    return written;
}

/* -------------------------------------------------------------------------
 * howm-style Float/Sink Reminder Collector ([YYYY-MM-DD]@ / ! / + / - / ~ / .)
 * ------------------------------------------------------------------------- */
static int64_t ymd_to_days(int y, int m, int d)
{
    /* Howard Hinnant civil-from-days formula */
    y -= (m <= 2);
    {
        int64_t era = (y >= 0 ? y : y - 399) / 400;
        int64_t yoe = (int64_t)y - era * 400;
        int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + doe;
    }
}

static int parse_howm_date_token(const wchar_t *p, const wchar_t *eol,
                                 int *oy, int *om, int *od, wchar_t *okind)
{
    int y, m, d;
    wchar_t k;
    /* Expect [YYYY-MM-DD]X (13 chars) */
    if (eol - p < 13) return 0;
    if (p[0] != L'[' || p[5] != L'-' || p[8] != L'-' || p[11] != L']') return 0;
    if (!iswdigit(p[1]) || !iswdigit(p[2]) || !iswdigit(p[3]) || !iswdigit(p[4]) ||
        !iswdigit(p[6]) || !iswdigit(p[7]) || !iswdigit(p[9]) || !iswdigit(p[10]))
        return 0;
    k = p[12];
    if (k != L'@' && k != L'!' && k != L'+' && k != L'-' && k != L'~' && k != L'.')
        return 0;
    y = (p[1] - L'0') * 1000 + (p[2] - L'0') * 100 + (p[3] - L'0') * 10 + (p[4] - L'0');
    m = (p[6] - L'0') * 10 + (p[7] - L'0');
    d = (p[9] - L'0') * 10 + (p[10] - L'0');
    if (m < 1 || m > 12 || d < 1 || d > 31) return 0;
    *oy = y; *om = m; *od = d; *okind = k;
    return 1;
}

static double compute_howm_priority(wchar_t kind, int d)
{
    /* d = target_day - today_day (negative = past/overdue) */
    switch (kind) {
    case L'!': /* Deadline: overdue rockets to top; approaches sharply within 7 days */
        if (d <= 0) return 1000.0 + (double)(-d) * 10.0;
        if (d <= 7) return 600.0 - (double)d * 50.0;
        return 100.0 / (double)(d + 1);
    case L'@': /* Schedule: today at top, next 7 days float, past sinks */
        if (d == 0) return 900.0;
        if (d > 0 && d <= 7) return 520.0 - (double)d * 40.0;
        if (d < 0) return 80.0 / (double)(-d + 1);
        return 50.0 / (double)(d + 1);
    case L'+': /* Todo: rises steadily after its date */
        if (d <= 0) {
            double v = 80.0 + (double)(-d) * 5.0;
            return (v > 450.0) ? 450.0 : v;
        }
        return 15.0 / (double)(d + 1);
    case L'-': /* Reminder: high on its date, sinks naturally as days pass */
        if (d <= 0) return 140.0 / (double)(-d + 1);
        return 5.0 / (double)(d + 1);
    case L'~': /* Defer: periodic wave every 30 days to resurface forgotten items */
        if (d <= 0) return 45.0 + 35.0 * sin(6.28318530718 * (double)(-d) / 30.0);
        return 2.0;
    case L'.': /* Done */
    default:
        return -1000.0 + (double)d * 0.01;
    }
}

static int cmp_reminder_desc(const void *pa, const void *pb)
{
    const CsReminder *a = (const CsReminder *)pa;
    const CsReminder *b = (const CsReminder *)pb;
    if (a->priority != b->priority)
        return (a->priority > b->priority) ? -1 : 1;
    if (a->days_diff != b->days_diff)
        return (a->days_diff < b->days_diff) ? -1 : 1;
    return 0;
}

int cs_store_collect_reminders(const CsStore *st, int include_done,
                               CsReminder *out, int max_out)
{
    SYSTEMTIME now;
    int64_t today_days;
    int pi, cnt = 0;

    if (!st || !out || max_out <= 0) return 0;
    GetLocalTime(&now);
    today_days = ymd_to_days(now.wYear, now.wMonth, now.wDay);

    for (pi = 0; pi < st->count; pi++) {
        const CsPage *pg = &st->pages[pi];
        const wchar_t *p = pg->body;
        int line_no = 1;
        if (!p || pg->body_len == 0) continue;

        while (*p) {
            const wchar_t *eol = p;
            const wchar_t *q;
            while (*eol && *eol != L'\r' && *eol != L'\n') eol++;

            for (q = p; q + 13 <= eol; q++) {
                int y, m, d;
                wchar_t kind;
                if (*q == L'[' && parse_howm_date_token(q, eol, &y, &m, &d, &kind)) {
                    if (kind == L'.' && !include_done) break;
                    if (cnt < max_out) {
                        CsReminder *r = &out[cnt++];
                        const wchar_t *ts = q + 13;
                        size_t slen, clen;
                        while (ts < eol && (*ts == L' ' || *ts == L'\t')) ts++;
                        slen = (size_t)(eol - ts);
                        clen = (slen < 179) ? slen : 179;
                        r->page_idx    = pi;
                        r->line_no     = line_no;
                        r->char_offset = (size_t)(q - pg->body);
                        r->year        = y;
                        r->month       = m;
                        r->day         = d;
                        r->kind        = kind;
                        r->days_diff   = (int)(ymd_to_days(y, m, d) - today_days);
                        r->priority    = compute_howm_priority(kind, r->days_diff);
                        memcpy(r->text, ts, clen * sizeof(wchar_t));
                        r->text[clen] = L'\0';
                    }
                    break;
                }
            }

            line_no++;
            if (*eol == L'\r' && eol[1] == L'\n') p = eol + 2;
            else if (*eol == L'\r' || *eol == L'\n') p = eol + 1;
            else break;
        }
    }

    if (cnt > 1)
        qsort(out, (size_t)cnt, sizeof(CsReminder), cmp_reminder_desc);
    return cnt;
}

int cs_extract_link_at(const wchar_t *text, size_t pos, wchar_t *out_link, size_t out_cap)
{
    size_t len;
    size_t ls, le, k;

    if (!text || !out_link || out_cap < 2) return 0;
    len = wcslen(text);
    if (pos > len) pos = len;

    /* Find current line bounds */
    ls = pos;
    while (ls > 0 && text[ls - 1] != L'\r' && text[ls - 1] != L'\n') ls--;
    le = pos;
    while (le < len && text[le] != L'\r' && text[le] != L'\n') le++;

    /* 0. Check if line has howm goto link `>>> keyword` */
    {
        const wchar_t *gt = wcsstr(text + ls, L">>> ");
        if (gt && gt < text + le) {
            const wchar_t *ks = gt + 4;
            const wchar_t *ke = text + le;
            while (ks < ke && (*ks == L' ' || *ks == L'\t')) ks++;
            while (ke > ks && (ke[-1] == L' ' || ke[-1] == L'\t')) ke--;
            if (ke > ks && text + pos >= gt) {
                size_t klen = (size_t)(ke - ks);
                if (klen + 4 >= out_cap) klen = out_cap - 4;
                wcscpy(out_link, L">>>");
                memcpy(out_link + 3, ks, klen * sizeof(wchar_t));
                out_link[3 + klen] = L'\0';
                return 1;
            }
        }
    }

    /* 1. Check if inside [[...]] or [...] */
    k = pos;
    while (k > ls && text[k - 1] != L'[' && text[k - 1] != L']') k--;
    if (k > ls && text[k - 1] == L'[') {
        size_t close = pos;
        while (close < le && text[close] != L']' && text[close] != L'[') close++;
        if (close < le && text[close] == L']' && close > k) {
            size_t end_k = close;
            size_t blen;
            /* Handle [[folder/Title#Heading|Alias]] */
            if (k >= ls + 2 && text[k - 2] == L'[') {
                size_t b = k;
                size_t s = k;
                while (b < close && text[b] != L'|' && text[b] != L'#') b++;
                end_k = b;
                while (b > k) {
                    if (text[b - 1] == L'/' || text[b - 1] == L'\\') {
                        s = b;
                        break;
                    }
                    b--;
                }
                k = s;
            }
            blen = end_k - k;
            if (blen == 0) return 0;
            if (blen >= out_cap) blen = out_cap - 1;
            memcpy(out_link, text + k, blen * sizeof(wchar_t));
            out_link[blen] = L'\0';
            if ((out_link[0] == L'*' || out_link[0] == L'/' || out_link[0] == L'-' || out_link[0] == L'_') &&
                wcschr(out_link, L' ') != NULL)
                return 0;
            return 1;
        }
    }

    /* 2. Check if on #tag */
    k = pos;
    while (k > ls && text[k - 1] != L' ' && text[k - 1] != L'\t' && text[k - 1] != L'[' && text[k - 1] != L']')
        k--;
    if (k < le && text[k] == L'#') {
        size_t te = k + 1;
        while (te < le && text[te] != L' ' && text[te] != L'\t' && text[te] != L'[' && text[te] != L']')
            te++;
        if (te > k + 1) {
            size_t tlen = te - (k + 1);
            if (tlen >= out_cap) tlen = out_cap - 1;
            memcpy(out_link, text + k + 1, tlen * sizeof(wchar_t));
            out_link[tlen] = L'\0';
            return 1;
        }
    }

    return 0;
}

/* -------------------------------------------------------------------------
 * VaNT (Vanilla Note Taker) / Generic CSV Import (RFC 4180)
 * ------------------------------------------------------------------------- */

static int csv_parse_timestamp(const wchar_t *s, int64_t *out_unix)
{
    int Y = 0, M = 0, D = 0, h = 0, m = 0, sec = 0;
    SYSTEMTIME st_loc;
    FILETIME ft_loc, ft_utc;
    ULARGE_INTEGER uli;
    size_t len;

    if (!s) return 0;
    while (*s == L' ' || *s == L'\t') s++;
    len = wcslen(s);
    while (len > 0 && (s[len - 1] == L' ' || s[len - 1] == L'\t')) len--;
    if (len < 8 || len > 32) return 0;

    if (swscanf(s, L"%4d-%2d-%2d %2d:%2d:%2d", &Y, &M, &D, &h, &m, &sec) >= 3 ||
        swscanf(s, L"%4d/%2d/%2d %2d:%2d:%2d", &Y, &M, &D, &h, &m, &sec) >= 3 ||
        swscanf(s, L"%4d-%2d-%2dT%2d:%2d:%2d", &Y, &M, &D, &h, &m, &sec) >= 3 ||
        (len == 14 && swscanf(s, L"%4d%2d%2d%2d%2d%2d", &Y, &M, &D, &h, &m, &sec) == 6)) {
        if (Y >= 1970 && Y <= 2100 && M >= 1 && M <= 12 && D >= 1 && D <= 31 &&
            h >= 0 && h <= 23 && m >= 0 && m <= 59 && sec >= 0 && sec <= 59) {
            memset(&st_loc, 0, sizeof(st_loc));
            st_loc.wYear = (WORD)Y;
            st_loc.wMonth = (WORD)M;
            st_loc.wDay = (WORD)D;
            st_loc.wHour = (WORD)h;
            st_loc.wMinute = (WORD)m;
            st_loc.wSecond = (WORD)sec;
            if (SystemTimeToFileTime(&st_loc, &ft_loc) &&
                LocalFileTimeToFileTime(&ft_loc, &ft_utc)) {
                uli.LowPart = ft_utc.dwLowDateTime;
                uli.HighPart = ft_utc.dwHighDateTime;
                if (uli.QuadPart > 116444736000000000ULL) {
                    *out_unix = (int64_t)((uli.QuadPart - 116444736000000000ULL) / 10000000ULL);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int csv_is_short_id_or_flag(const wchar_t *s)
{
    size_t i, len;
    if (!s) return 1;
    while (*s == L' ' || *s == L'\t') s++;
    len = wcslen(s);
    while (len > 0 && (s[len - 1] == L' ' || s[len - 1] == L'\t')) len--;
    if (len == 0) return 1;
    if (_wcsicmp(s, L"true") == 0 || _wcsicmp(s, L"false") == 0) return 1;
    if (len <= 10) {
        int all_dig = 1;
        for (i = 0; i < len; i++) {
            if (s[i] < L'0' || s[i] > L'9') { all_dig = 0; break; }
        }
        if (all_dig) return 1;
    }
    return 0;
}

static int csv_ci_contains(const wchar_t *hay, const wchar_t *needle)
{
    size_t nlen;
    const wchar_t *p;
    if (!hay || !needle || !needle[0]) return 0;
    nlen = wcslen(needle);
    for (p = hay; *p; p++) {
        if (_wcsnicmp(p, needle, nlen) == 0) return 1;
    }
    return 0;
}

static int csv_read_row(const wchar_t **pp, wchar_t **cols, int max_cols)
{
    const wchar_t *p = *pp;
    int c = 0;
    if (!p || !*p) return 0;

    while (*p) {
        wchar_t *buf = NULL;
        size_t len = 0, cap = 64;
        buf = (wchar_t *)malloc(cap * sizeof(wchar_t));
        if (!buf) break;

        if (*p == L'"') {
            p++;
            while (*p) {
                if (*p == L'"') {
                    if (p[1] == L'"') {
                        if (len + 2 >= cap) { cap *= 2; buf = (wchar_t *)realloc(buf, cap * sizeof(wchar_t)); }
                        if (buf) buf[len++] = L'"';
                        p += 2;
                    } else {
                        p++;
                        break;
                    }
                } else {
                    if (len + 2 >= cap) { cap *= 2; buf = (wchar_t *)realloc(buf, cap * sizeof(wchar_t)); }
                    if (buf) buf[len++] = *p;
                    p++;
                }
            }
            while (*p && *p != L',' && *p != L'\r' && *p != L'\n') p++;
        } else {
            while (*p && *p != L',' && *p != L'\r' && *p != L'\n') {
                if (len + 2 >= cap) { cap *= 2; buf = (wchar_t *)realloc(buf, cap * sizeof(wchar_t)); }
                if (buf) buf[len++] = *p;
                p++;
            }
        }
        if (buf) buf[len] = L'\0';
        if (c < max_cols) cols[c++] = buf;
        else free(buf);

        if (*p == L',') {
            p++;
            if (*p == L'\0' || *p == L'\r' || *p == L'\n') {
                if (c < max_cols) {
                    cols[c] = (wchar_t *)calloc(1, sizeof(wchar_t));
                    if (cols[c]) c++;
                }
                if (*p == L'\r') p++;
                if (*p == L'\n') p++;
                break;
            }
            continue;
        }
        if (*p == L'\r') p++;
        if (*p == L'\n') p++;
        break;
    }

    *pp = p;
    return c;
}

static void csv_free_row(wchar_t **cols, int cnt)
{
    int i;
    for (i = 0; i < cnt; i++) {
        free(cols[i]);
        cols[i] = NULL;
    }
}

static void csv_apply_file_mtime(const wchar_t *path, int64_t unix_ts)
{
    HANDLE h;
    ULARGE_INTEGER uli;
    FILETIME ft;
    if (!path || !path[0] || unix_ts <= 0) return;
    uli.QuadPart = ((uint64_t)unix_ts * 10000000ULL) + 116444736000000000ULL;
    ft.dwLowDateTime = uli.LowPart;
    ft.dwHighDateTime = uli.HighPart;
    h = CreateFileW(path, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        SetFileTime(h, NULL, NULL, &ft);
        CloseHandle(h);
    }
}

int cs_store_import_vant_csv(CsStore *st, const wchar_t *csv_path, int *imported_count)
{
    HANDLE h;
    LARGE_INTEGER fsz;
    char *raw = NULL;
    DWORD rd = 0;
    wchar_t *wtext = NULL;
    const wchar_t *p;
    wchar_t *cols[32];
    int ncols, row_idx = 0, cnt = 0;
    int col_title = -1, col_body = -1, col_updated = -1, col_created = -1, col_pinned = -1;
    int has_header = 0;

    if (imported_count) *imported_count = 0;
    if (!st || !csv_path || !csv_path[0]) return 0;

    h = CreateFileW(csv_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    if (!GetFileSizeEx(h, &fsz) || fsz.QuadPart <= 0 || fsz.QuadPart > 128LL * 1024LL * 1024LL) {
        CloseHandle(h);
        return 0;
    }
    raw = (char *)malloc((size_t)fsz.QuadPart + 1);
    if (!raw) { CloseHandle(h); return 0; }
    ReadFile(h, raw, (DWORD)fsz.QuadPart, &rd, NULL);
    CloseHandle(h);
    raw[rd] = '\0';

    wtext = cs_decode_text_auto(raw, (size_t)rd);
    free(raw);
    if (!wtext) return 0;

    p = wtext;
    while (*p) {
        int i;
        memset(cols, 0, sizeof(cols));
        ncols = csv_read_row(&p, cols, 32);
        if (ncols <= 0) break;

        /* Detect optional header row on row 0 */
        if (row_idx == 0) {
            int hdr_hits = 0;
            for (i = 0; i < ncols; i++) {
                const wchar_t *s = cols[i] ? cols[i] : L"";
                if (wcslen(s) > 32 || wcschr(s, L'\n')) continue;
                if (col_title < 0 && (_wcsicmp(s, L"title") == 0 || _wcsicmp(s, L"subject") == 0 ||
                    csv_ci_contains(s, L"\u30BF\u30A4\u30C8\u30EB") || csv_ci_contains(s, L"\u898B\u51FA\u3057") ||
                    csv_ci_contains(s, L"\u4EF6\u540D"))) {
                    col_title = i; hdr_hits++;
                } else if (col_body < 0 && (_wcsicmp(s, L"body") == 0 || _wcsicmp(s, L"content") == 0 ||
                    _wcsicmp(s, L"text") == 0 || _wcsicmp(s, L"note") == 0 || _wcsicmp(s, L"memo") == 0 ||
                    csv_ci_contains(s, L"\u672C\u6587") || csv_ci_contains(s, L"\u5185\u5BB9") ||
                    csv_ci_contains(s, L"\u30E1\u30E2"))) {
                    col_body = i; hdr_hits++;
                } else if (col_updated < 0 && (csv_ci_contains(s, L"updat") || csv_ci_contains(s, L"modif") ||
                    csv_ci_contains(s, L"\u66F4\u65B0"))) {
                    col_updated = i; hdr_hits++;
                } else if (col_created < 0 && (csv_ci_contains(s, L"creat") || csv_ci_contains(s, L"date") ||
                    csv_ci_contains(s, L"\u4F5C\u6210") || csv_ci_contains(s, L"\u65E5\u6642"))) {
                    col_created = i; hdr_hits++;
                } else if (col_pinned < 0 && (csv_ci_contains(s, L"pin") || csv_ci_contains(s, L"star") ||
                    csv_ci_contains(s, L"fav") || csv_ci_contains(s, L"\u30D4\u30F3"))) {
                    col_pinned = i; hdr_hits++;
                }
            }
            if (hdr_hits >= 1 && (col_body >= 0 || col_title >= 0)) {
                has_header = 1;
                csv_free_row(cols, ncols);
                row_idx++;
                continue;
            }
            col_title = col_body = col_updated = col_created = col_pinned = -1;
        }

        /* Extract title, body, timestamp, pinned for this row */
        {
            const wchar_t *r_title = NULL;
            const wchar_t *r_body = NULL;
            int64_t ts = 0;
            int pinned = 0;

            if (has_header) {
                if (col_title >= 0 && col_title < ncols) r_title = cols[col_title];
                if (col_body  >= 0 && col_body  < ncols) r_body  = cols[col_body];
                if (col_updated >= 0 && col_updated < ncols) csv_parse_timestamp(cols[col_updated], &ts);
                if (ts == 0 && col_created >= 0 && col_created < ncols) csv_parse_timestamp(cols[col_created], &ts);
                if (col_pinned >= 0 && col_pinned < ncols && cols[col_pinned]) {
                    const wchar_t *ps = cols[col_pinned];
                    if (_wcsicmp(ps, L"1") == 0 || _wcsicmp(ps, L"true") == 0 || _wcsicmp(ps, L"yes") == 0)
                        pinned = 1;
                }
            } else {
                int text_cols[32], tcnt = 0;
                for (i = 0; i < ncols; i++) {
                    int64_t tmp_ts = 0;
                    if (!cols[i] || !cols[i][0]) continue;
                    if (csv_parse_timestamp(cols[i], &tmp_ts)) {
                        if (tmp_ts > ts) ts = tmp_ts;
                    } else if (!csv_is_short_id_or_flag(cols[i])) {
                        text_cols[tcnt++] = i;
                    }
                }
                if (tcnt == 1) {
                    r_body = cols[text_cols[0]];
                } else if (tcnt >= 2) {
                    int best_b = text_cols[0];
                    size_t best_len = wcslen(cols[best_b]);
                    for (i = 1; i < tcnt; i++) {
                        size_t l = wcslen(cols[text_cols[i]]);
                        if (l > best_len) { best_len = l; best_b = text_cols[i]; }
                    }
                    r_body = cols[best_b];
                    for (i = 0; i < tcnt; i++) {
                        if (text_cols[i] != best_b && !wcschr(cols[text_cols[i]], L'\n')) {
                            r_title = cols[text_cols[i]];
                            break;
                        }
                    }
                }
            }

            if ((r_title && r_title[0]) || (r_body && r_body[0])) {
                wchar_t title_buf[160];
                wchar_t uniq_title[180];
                const wchar_t *body_rest = r_body ? r_body : L"";
                int idx, suffix = 2;

                title_buf[0] = L'\0';
                if (r_title && r_title[0]) {
                    const wchar_t *s = r_title;
                    size_t tl = 0;
                    while (*s == L' ' || *s == L'\t' || *s == L'\r' || *s == L'\n') s++;
                    while (s[tl] && s[tl] != L'\r' && s[tl] != L'\n' && tl < 120) tl++;
                    while (tl > 0 && (s[tl - 1] == L' ' || s[tl - 1] == L'\t')) tl--;
                    memcpy(title_buf, s, tl * sizeof(wchar_t));
                    title_buf[tl] = L'\0';
                } else if (r_body && r_body[0]) {
                    const wchar_t *s = r_body;
                    size_t tl = 0;
                    while (*s == L' ' || *s == L'\t' || *s == L'\r' || *s == L'\n') s++;
                    while (s[tl] && s[tl] != L'\r' && s[tl] != L'\n' && tl < 100) tl++;
                    while (tl > 0 && (s[tl - 1] == L' ' || s[tl - 1] == L'\t')) tl--;
                    memcpy(title_buf, s, tl * sizeof(wchar_t));
                    title_buf[tl] = L'\0';
                    /* Advance body_rest past the first line so title isn't duplicated */
                    body_rest = s + tl;
                    while (*body_rest == L' ' || *body_rest == L'\t') body_rest++;
                    if (*body_rest == L'\r') body_rest++;
                    if (*body_rest == L'\n') body_rest++;
                }

                if (!title_buf[0]) {
                    _snwprintf(title_buf, 159, L"Note-%d", cnt + 1);
                    title_buf[159] = L'\0';
                }

                wcsncpy(uniq_title, title_buf, 179);
                uniq_title[179] = L'\0';
                while (cs_store_find(st, uniq_title) >= 0 && suffix < 1000) {
                    _snwprintf(uniq_title, 179, L"%ls (%d)", title_buf, suffix++);
                    uniq_title[179] = L'\0';
                }

                /* Normalize lone \n to \r\n for Win32 RichEdit */
                {
                    size_t blen = wcslen(body_rest);
                    wchar_t *norm = (wchar_t *)malloc((blen * 2 + 4) * sizeof(wchar_t));
                    size_t oi = 0, ii;
                    if (norm) {
                        for (ii = 0; ii < blen; ii++) {
                            if (body_rest[ii] == L'\n' && (ii == 0 || body_rest[ii - 1] != L'\r'))
                                norm[oi++] = L'\r';
                            norm[oi++] = body_rest[ii];
                        }
                        norm[oi] = L'\0';
                        idx = cs_store_create_or_open(st, uniq_title, norm);
                        free(norm);
                    } else {
                        idx = cs_store_create_or_open(st, uniq_title, body_rest);
                    }
                }

                if (idx >= 0 && idx < st->count) {
                    if (pinned) st->pages[idx].pinned = 1;
                    if (ts > 0) {
                        st->pages[idx].updated = ts;
                        if (!st->is_vault) {
                            wchar_t fpath[MAX_PATH * 2];
                            _snwprintf(fpath, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, st->pages[idx].filename);
                            fpath[MAX_PATH * 2 - 1] = L'\0';
                            csv_apply_file_mtime(fpath, ts);
                        }
                    }
                    cnt++;
                }
            }
        }

        csv_free_row(cols, ncols);
        row_idx++;
    }

    free(wtext);
    if (cnt > 0) {
        if (st->is_vault)
            hn_vault_save(st);
        else
            save_pins_meta(st);
    }
    if (imported_count) *imported_count = cnt;
    return (cnt > 0) ? 1 : 0;
}

/* -------------------------------------------------------------------------
 * Reassign page created/updated timestamps from dates found in title/body
 * ------------------------------------------------------------------------- */
static void apply_file_times_both(const wchar_t *path, int64_t unix_ts)
{
    HANDLE h;
    ULARGE_INTEGER uli;
    FILETIME ft;
    if (!path || !path[0] || unix_ts <= 0) return;
    uli.QuadPart = ((uint64_t)unix_ts * 10000000ULL) + 116444736000000000ULL;
    ft.dwLowDateTime = uli.LowPart;
    ft.dwHighDateTime = uli.HighPart;
    h = CreateFileW(path, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        SetFileTime(h, &ft, NULL, &ft);
        CloseHandle(h);
    }
}

static int parse_date_token_at(const wchar_t *s, int64_t *out_ts)
{
    int y = 0, m = 0, d = 0, hh = 12, mm = 0, ss = 0;
    const wchar_t *p = s;
    struct tm t;
    time_t tv;

    if (!s || !iswdigit(s[0]) || !iswdigit(s[1]) || !iswdigit(s[2]) || !iswdigit(s[3]))
        return 0;
    y = (s[0] - L'0') * 1000 + (s[1] - L'0') * 100 + (s[2] - L'0') * 10 + (s[3] - L'0');
    if (y < 1970 || y > 2199) return 0;
    p = s + 4;

    if (*p == L'-' || *p == L'/' || *p == L'.') {
        wchar_t sep = *p++;
        if (!iswdigit(*p)) return 0;
        m = *p++ - L'0';
        if (iswdigit(*p)) m = m * 10 + (*p++ - L'0');
        if (*p != sep) return 0;
        p++;
        if (!iswdigit(*p)) return 0;
        d = *p++ - L'0';
        if (iswdigit(*p)) d = d * 10 + (*p++ - L'0');
        if (iswdigit(*p)) return 0;
    } else if (*p == L'\u5E74') { /* 年 */
        p++;
        while (*p == L' ') p++;
        if (!iswdigit(*p)) return 0;
        m = *p++ - L'0';
        if (iswdigit(*p)) m = m * 10 + (*p++ - L'0');
        while (*p == L' ') p++;
        if (*p != L'\u6708') return 0; /* 月 */
        p++;
        while (*p == L' ') p++;
        if (!iswdigit(*p)) return 0;
        d = *p++ - L'0';
        if (iswdigit(*p)) d = d * 10 + (*p++ - L'0');
        while (*p == L' ') p++;
        if (*p != L'\u65E5') return 0; /* 日 */
        p++;
    } else {
        return 0;
    }

    if (m < 1 || m > 12 || d < 1 || d > 31) return 0;

    /* Optional time HH:MM[:SS] */
    {
        const wchar_t *tp = p;
        if (*tp == L'T' || *tp == L't' || *tp == L' ' || *tp == L'\t') {
            while (*tp == L' ' || *tp == L'\t' || *tp == L'T' || *tp == L't') tp++;
            if (iswdigit(tp[0])) {
                int th = *tp++ - L'0';
                if (iswdigit(*tp)) th = th * 10 + (*tp++ - L'0');
                if (*tp == L':' && iswdigit(tp[1])) {
                    int tm_m;
                    tp++;
                    tm_m = *tp++ - L'0';
                    if (iswdigit(*tp)) tm_m = tm_m * 10 + (*tp++ - L'0');
                    if (th >= 0 && th <= 23 && tm_m >= 0 && tm_m <= 59) {
                        hh = th; mm = tm_m;
                        if (*tp == L':' && iswdigit(tp[1])) {
                            int ts_s;
                            tp++;
                            ts_s = *tp++ - L'0';
                            if (iswdigit(*tp)) ts_s = ts_s * 10 + (*tp++ - L'0');
                            if (ts_s >= 0 && ts_s <= 59) ss = ts_s;
                        }
                    }
                }
            }
        }
    }

    memset(&t, 0, sizeof(t));
    t.tm_year = y - 1900;
    t.tm_mon  = m - 1;
    t.tm_mday = d;
    t.tm_hour = hh;
    t.tm_min  = mm;
    t.tm_sec  = ss;
    t.tm_isdst = -1;
    tv = mktime(&t);
    if (tv == (time_t)-1 || tv <= 0) return 0;
    if (out_ts) *out_ts = (int64_t)tv;
    return 1;
}

static int find_first_date_in_range(const wchar_t *s, const wchar_t *end, int64_t *out_ts)
{
    const wchar_t *p = s;
    if (!s || !end || s >= end) return 0;
    while (p < end) {
        if (iswdigit(*p) && (p == s || !iswdigit(p[-1]))) {
            if (parse_date_token_at(p, out_ts)) return 1;
        }
        p++;
    }
    return 0;
}

static int extract_page_body_date(const CsPage *pg, int64_t *out_ts)
{
    const wchar_t *body;
    const wchar_t *p;
    if (!pg) return 0;
    body = pg->body ? pg->body : L"";

    /* 1. Check labeled date lines (YAML frontmatter or top metadata lines) */
    p = body;
    {
        int line_no = 0;
        while (*p && line_no < 25) {
            const wchar_t *eol = p;
            const wchar_t *t = p;
            while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
            while (t < eol && (*t == L' ' || *t == L'\t')) t++;
            if ((eol - t >= 5 && _wcsnicmp(t, L"date:", 5) == 0) ||
                (eol - t >= 8 && _wcsnicmp(t, L"created:", 8) == 0) ||
                (eol - t >= 11 && _wcsnicmp(t, L"created_at:", 11) == 0) ||
                (eol - t >= 8 && _wcsnicmp(t, L"updated:", 8) == 0) ||
                (eol - t >= 3 && wcsncmp(t, L"\u65E5\u4ED8:", 3) == 0) ||
                (eol - t >= 3 && wcsncmp(t, L"\u65E5\u4ED8\uFF1A", 3) == 0) ||
                (eol - t >= 4 && wcsncmp(t, L"\u4F5C\u6210\u65E5:", 4) == 0) ||
                (eol - t >= 4 && wcsncmp(t, L"\u4F5C\u6210\u65E5\uFF1A", 4) == 0)) {
                if (find_first_date_in_range(t, eol, out_ts))
                    return 1;
            }
            p = eol;
            if (*p == L'\r') p++;
            if (*p == L'\n') p++;
            line_no++;
        }
    }

    /* 2. Check title */
    if (pg->title[0] && find_first_date_in_range(pg->title, pg->title + wcslen(pg->title), out_ts))
        return 1;

    /* 3. Scan body lines (skip URLs) */
    p = body;
    while (*p) {
        const wchar_t *eol = p;
        const wchar_t *q = p;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
        while (q < eol) {
            if ((eol - q >= 7 && _wcsnicmp(q, L"http://", 7) == 0) ||
                (eol - q >= 8 && _wcsnicmp(q, L"https://", 8) == 0)) {
                while (q < eol && !iswspace(*q) && *q != L']' && *q != L')') q++;
                continue;
            }
            if (iswdigit(*q) && (q == p || !iswdigit(q[-1]))) {
                if (parse_date_token_at(q, out_ts)) return 1;
            }
            q++;
        }
        p = eol;
        if (*p == L'\r') p++;
        if (*p == L'\n') p++;
    }
    return 0;
}

int cs_store_reassign_dates_from_body(CsStore *st, int *updated_count)
{
    int i, cnt = 0;
    if (updated_count) *updated_count = 0;
    if (!st) return 0;

    for (i = 0; i < st->count; i++) {
        int64_t ts = 0;
        if (extract_page_body_date(&st->pages[i], &ts) && ts > 0) {
            st->pages[i].created = ts;
            st->pages[i].updated = ts;
            if (!st->is_vault && st->pages[i].filename[0]) {
                wchar_t fpath[MAX_PATH * 2];
                _snwprintf(fpath, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, st->pages[i].filename);
                fpath[MAX_PATH * 2 - 1] = L'\0';
                apply_file_times_both(fpath, ts);
            }
            cnt++;
        }
    }

    if (cnt > 0 && st->is_vault) {
        hn_vault_save(st);
    }
    if (updated_count) *updated_count = cnt;
    return 1;
}

/* -------------------------------------------------------------------------
 * Image asset removal from page & Store, and unused image cleanup
 * ------------------------------------------------------------------------- */
static void normalize_path_slashes(const wchar_t *src, wchar_t *dst, size_t cap)
{
    size_t i = 0;
    if (!dst || cap == 0) return;
    while (src && src[i] && i + 1 < cap) {
        dst[i] = (src[i] == L'/') ? L'\\' : src[i];
        i++;
    }
    dst[i] = L'\0';
}

int cs_store_is_path_in_store(const CsStore *st, const wchar_t *full_path)
{
    wchar_t base[MAX_PATH * 2], p[MAX_PATH * 2];
    size_t blen;
    if (!st || !st->notes_dir[0] || !full_path || !full_path[0]) return 0;
    normalize_path_slashes(st->notes_dir, base, MAX_PATH * 2);
    normalize_path_slashes(full_path, p, MAX_PATH * 2);
    blen = wcslen(base);
    while (blen > 0 && base[blen - 1] == L'\\') base[--blen] = L'\0';
    if (blen == 0) return 0;
    if (_wcsnicmp(p, base, blen) != 0) return 0;
    return (p[blen] == L'\\');
}

static int token_matches_image_path(const CsStore *st, const wchar_t *tok, size_t tok_len,
                                    const wchar_t *norm_full, const wchar_t *base_name)
{
    wchar_t tmp[MAX_PATH * 2], resolved[MAX_PATH * 2];
    size_t clen;
    if (!tok || tok_len == 0) return 0;
    clen = (tok_len < MAX_PATH * 2 - 1) ? tok_len : (MAX_PATH * 2 - 1);
    memcpy(tmp, tok, clen * sizeof(wchar_t));
    tmp[clen] = L'\0';
    while (clen > 0 && iswspace(tmp[clen - 1])) tmp[--clen] = L'\0';
    if (clen == 0) return 0;
    if (_wcsnicmp(tmp, L"http://", 7) == 0 || _wcsnicmp(tmp, L"https://", 8) == 0) return 0;

    if ((tmp[0] && tmp[1] == L':') || tmp[0] == L'\\') {
        normalize_path_slashes(tmp, resolved, MAX_PATH * 2);
    } else {
        const wchar_t *rel = tmp;
        if (wcsncmp(rel, L"./", 2) == 0 || wcsncmp(rel, L".\\", 2) == 0) rel += 2;
        _snwprintf(resolved, MAX_PATH * 2 - 1, L"%ls\\%ls", st->notes_dir, rel);
        resolved[MAX_PATH * 2 - 1] = L'\0';
        normalize_path_slashes(resolved, resolved, MAX_PATH * 2);
    }
    if (_wcsicmp(resolved, norm_full) == 0) return 1;
    if (base_name && base_name[0]) {
        const wchar_t *bn = wcsrchr(resolved, L'\\');
        bn = bn ? (bn + 1) : resolved;
        if (_wcsicmp(bn, base_name) == 0 && wcschr(tmp, L'/') == NULL && wcschr(tmp, L'\\') == NULL)
            return 1;
    }
    return 0;
}

static int body_references_image(const CsStore *st, const wchar_t *body,
                                 const wchar_t *norm_full, const wchar_t *base_name)
{
    const wchar_t *p = body;
    if (!body) return 0;
    while (*p) {
        /* Markdown image ![alt](path) */
        if (p[0] == L'!' && p[1] == L'[') {
            const wchar_t *cb = wcschr(p + 2, L']');
            if (cb && cb[1] == L'(') {
                const wchar_t *cp = wcschr(cb + 2, L')');
                if (cp && token_matches_image_path(st, cb + 2, (size_t)(cp - (cb + 2)), norm_full, base_name))
                    return 1;
            }
        }
        /* Cosense / wiki [path] or [[path]] */
        if (*p == L'[') {
            const wchar_t *s = (p[1] == L'[') ? (p + 2) : (p + 1);
            const wchar_t *ce = wcschr(s, L']');
            if (ce && token_matches_image_path(st, s, (size_t)(ce - s), norm_full, base_name))
                return 1;
        }
        p++;
    }
    return 0;
}

int cs_store_count_image_refs(const CsStore *st, const wchar_t *full_img_path, int exclude_page_idx)
{
    wchar_t norm[MAX_PATH * 2];
    const wchar_t *bn;
    int i, refs = 0;
    if (!st || !full_img_path || !full_img_path[0]) return 0;
    normalize_path_slashes(full_img_path, norm, MAX_PATH * 2);
    bn = wcsrchr(norm, L'\\');
    bn = bn ? (bn + 1) : norm;

    for (i = 0; i < st->count; i++) {
        if (i == exclude_page_idx) continue;
        if (body_references_image(st, st->pages[i].body, norm, bn))
            refs++;
    }
    return refs;
}

int cs_store_remove_image_from_page(CsStore *st, int page_idx, const wchar_t *full_img_path, int delete_file)
{
    wchar_t norm[MAX_PATH * 2];
    const wchar_t *bn;
    const wchar_t *body;
    size_t blen;
    wchar_t *out;
    size_t oi = 0;
    const wchar_t *p;
    int removed_any = 0;

    if (!st || page_idx < 0 || page_idx >= st->count || !full_img_path || !full_img_path[0])
        return 0;
    normalize_path_slashes(full_img_path, norm, MAX_PATH * 2);
    bn = wcsrchr(norm, L'\\');
    bn = bn ? (bn + 1) : norm;

    body = st->pages[page_idx].body ? st->pages[page_idx].body : L"";
    blen = wcslen(body);
    out = (wchar_t *)malloc((blen + 4) * sizeof(wchar_t));
    if (!out) return 0;

    p = body;
    while (*p) {
        const wchar_t *eol = p;
        const wchar_t *q = p;
        size_t line_start_oi = oi;
        int line_removed = 0;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;

        while (q < eol) {
            if (q[0] == L'!' && q + 1 < eol && q[1] == L'[') {
                const wchar_t *cb = q + 2;
                while (cb < eol && *cb != L']') cb++;
                if (cb + 2 < eol && cb[1] == L'(') {
                    const wchar_t *cp = cb + 2;
                    while (cp < eol && *cp != L')') cp++;
                    if (cp < eol && token_matches_image_path(st, cb + 2, (size_t)(cp - (cb + 2)), norm, bn)) {
                        q = cp + 1;
                        line_removed = 1;
                        removed_any = 1;
                        continue;
                    }
                }
            }
            if (*q == L'[') {
                int dbl = (q + 1 < eol && q[1] == L'[') ? 1 : 0;
                const wchar_t *s = q + (dbl ? 2 : 1);
                const wchar_t *ce = s;
                while (ce < eol && *ce != L']') ce++;
                if (ce < eol && (!dbl || (ce + 1 < eol && ce[1] == L']')) &&
                    token_matches_image_path(st, s, (size_t)(ce - s), norm, bn)) {
                    q = ce + (dbl ? 2 : 1);
                    line_removed = 1;
                    removed_any = 1;
                    continue;
                }
            }
            out[oi++] = *q++;
        }

        if (line_removed) {
            /* If the entire line became empty/whitespace, drop this line and its newline */
            int only_ws = 1;
            size_t k;
            for (k = line_start_oi; k < oi; k++) {
                if (!iswspace(out[k])) { only_ws = 0; break; }
            }
            if (only_ws && line_start_oi > 0) {
                oi = line_start_oi;
                p = eol;
                if (*p == L'\r') p++;
                if (*p == L'\n') p++;
                continue;
            }
        }

        p = eol;
        if (*p == L'\r') out[oi++] = *p++;
        if (*p == L'\n') out[oi++] = *p++;
    }
    out[oi] = L'\0';

    if (removed_any) {
        cs_store_save_page(st, page_idx, out);
    }
    free(out);

    if (delete_file && !st->is_vault && cs_store_is_path_in_store(st, norm)) {
        if (DeleteFileW(norm)) {
            /* Try removing parent directory if it became empty (only inside image/ or _assets/) */
            wchar_t parent[MAX_PATH * 2];
            wchar_t *sl;
            wcsncpy(parent, norm, MAX_PATH * 2 - 1);
            parent[MAX_PATH * 2 - 1] = L'\0';
            sl = wcsrchr(parent, L'\\');
            if (sl) {
                *sl = L'\0';
                if (_wcsicmp(parent, st->notes_dir) != 0 && _wcsicmp(parent, st->assets_dir) != 0)
                    RemoveDirectoryW(parent);
            }
        }
    }
    return removed_any || delete_file;
}

static int is_image_ext_w(const wchar_t *name)
{
    const wchar_t *ext = wcsrchr(name, L'.');
    if (!ext) return 0;
    return (_wcsicmp(ext, L".png") == 0 || _wcsicmp(ext, L".jpg") == 0 ||
            _wcsicmp(ext, L".jpeg") == 0 || _wcsicmp(ext, L".webp") == 0 ||
            _wcsicmp(ext, L".bmp") == 0 || _wcsicmp(ext, L".gif") == 0 ||
            _wcsicmp(ext, L".tif") == 0 || _wcsicmp(ext, L".tiff") == 0);
}

static void clean_unused_images_dir(const CsStore *st, const wchar_t *dir, int dry_run, int *out_cnt)
{
    wchar_t pat[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE hf;

    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*", dir);
    pat[MAX_PATH * 2 - 1] = L'\0';
    hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;

    do {
        wchar_t child[MAX_PATH * 2];
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        _snwprintf(child, MAX_PATH * 2 - 1, L"%ls\\%ls", dir, fd.cFileName);
        child[MAX_PATH * 2 - 1] = L'\0';
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            clean_unused_images_dir(st, child, dry_run, out_cnt);
            if (!dry_run) RemoveDirectoryW(child);
        } else if (is_image_ext_w(fd.cFileName)) {
            if (cs_store_count_image_refs(st, child, -1) == 0) {
                if (!dry_run) DeleteFileW(child);
                if (out_cnt) (*out_cnt)++;
            }
        }
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
}

int cs_store_clean_unused_images(const CsStore *st, int dry_run, int *out_count)
{
    wchar_t dir1[MAX_PATH * 2], dir2[MAX_PATH * 2];
    int cnt = 0;
    if (out_count) *out_count = 0;
    if (!st || st->is_vault || !st->notes_dir[0]) return 0;

    _snwprintf(dir1, MAX_PATH * 2 - 1, L"%ls\\image", st->notes_dir);
    dir1[MAX_PATH * 2 - 1] = L'\0';
    clean_unused_images_dir(st, dir1, dry_run, &cnt);

    _snwprintf(dir2, MAX_PATH * 2 - 1, L"%ls\\_assets", st->notes_dir);
    dir2[MAX_PATH * 2 - 1] = L'\0';
    clean_unused_images_dir(st, dir2, dry_run, &cnt);

    if (out_count) *out_count = cnt;
    return 1;
}
