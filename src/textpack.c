#include "textpack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* =========================================================================
 * Minimal CRC32 + RFC 1951 Raw DEFLATE Decompressor (for .textpack import)
 * ========================================================================= */

static uint32_t g_crc32_tab[256];
static int g_crc32_init = 0;

static void crc32_init(void)
{
    uint32_t i, j, c;
    if (g_crc32_init) return;
    for (i = 0; i < 256; i++) {
        c = i;
        for (j = 0; j < 8; j++)
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        g_crc32_tab[i] = c;
    }
    g_crc32_init = 1;
}

static uint32_t calc_crc32(const uint8_t *data, size_t len)
{
    uint32_t c = 0xFFFFFFFFu;
    size_t i;
    crc32_init();
    for (i = 0; i < len; i++)
        c = g_crc32_tab[(c ^ data[i]) & 0xFFu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static void wr16(FILE *fp, uint16_t v) { uint8_t b[2] = { (uint8_t)(v & 0xFF), (uint8_t)(v >> 8) }; fwrite(b, 1, 2, fp); }
static void wr32(FILE *fp, uint32_t v) { uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) }; fwrite(b, 1, 4, fp); }

/* Raw DEFLATE (method 8) inflater */
typedef struct InfHuff {
    uint16_t count[16];
    uint16_t sym[288];
} InfHuff;

typedef struct InfState {
    const uint8_t *src;
    size_t src_len, src_pos;
    uint32_t bit_buf;
    int bit_cnt;
    uint8_t *dst;
    size_t dst_pos, dst_cap, max_out;
} InfState;

static int inf_grow(InfState *s, size_t need)
{
    size_t ncap;
    uint8_t *nb;
    if (s->dst_pos + need <= s->dst_cap) return 1;
    if (s->dst_pos + need > s->max_out) return 0;
    ncap = s->dst_cap ? s->dst_cap * 2 : 16384;
    while (ncap < s->dst_pos + need) {
        if (ncap > s->max_out / 2) { ncap = s->max_out; break; }
        ncap *= 2;
    }
    nb = (uint8_t *)realloc(s->dst, ncap);
    if (!nb) return 0;
    s->dst = nb;
    s->dst_cap = ncap;
    return 1;
}

static uint32_t inf_bits(InfState *s, int n)
{
    uint32_t v;
    while (s->bit_cnt < n) {
        if (s->src_pos >= s->src_len) return 0;
        s->bit_buf |= ((uint32_t)s->src[s->src_pos++]) << s->bit_cnt;
        s->bit_cnt += 8;
    }
    v = s->bit_buf & ((1u << n) - 1u);
    s->bit_buf >>= n;
    s->bit_cnt -= n;
    return v;
}

static int inf_build_huff(InfHuff *h, const uint8_t *lens, int n)
{
    uint16_t offs[16];
    int i, sum = 0;
    memset(h->count, 0, sizeof(h->count));
    for (i = 0; i < n; i++) {
        if (lens[i] > 15) return 0;
        h->count[lens[i]]++;
    }
    h->count[0] = 0;
    for (i = 1; i <= 15; i++) {
        offs[i] = (uint16_t)sum;
        sum += h->count[i];
    }
    for (i = 0; i < n; i++) {
        if (lens[i]) h->sym[offs[lens[i]]++] = (uint16_t)i;
    }
    return 1;
}

static int inf_decode_sym(InfState *s, const InfHuff *h)
{
    int code = 0, first = 0, index = 0, len;
    for (len = 1; len <= 15; len++) {
        int c = h->count[len];
        code |= (int)inf_bits(s, 1);
        if (code - c < first) return h->sym[index + (code - first)];
        index += c;
        first = (first + c) << 1;
        code <<= 1;
    }
    return -1;
}

static int inflate_raw(const uint8_t *src, size_t src_len, size_t max_out, uint8_t **out_buf, size_t *out_len)
{
    static const uint16_t lbase[29] = {
        3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,
        35,43,51,59,67,83,99,115,131,163,195,227,258
    };
    static const uint8_t lextra[29] = {
        0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,
        3,3,3,3,4,4,4,4,5,5,5,5,0
    };
    static const uint16_t dbase[30] = {
        1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,
        257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577
    };
    static const uint8_t dextra[30] = {
        0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,
        7,7,8,8,9,9,10,10,11,11,12,12,13,13
    };
    static const uint8_t clord[19] = {
        16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15
    };
    InfState st;
    int bfinal = 0;

    memset(&st, 0, sizeof(st));
    st.src = src; st.src_len = src_len; st.max_out = max_out;

    while (!bfinal) {
        int btype;
        bfinal = (int)inf_bits(&st, 1);
        btype  = (int)inf_bits(&st, 2);
        if (btype == 0) {
            uint16_t len, nlen;
            st.bit_buf = 0; st.bit_cnt = 0;
            if (st.src_pos + 4 > st.src_len) goto fail;
            len  = rd16(st.src + st.src_pos); st.src_pos += 2;
            nlen = rd16(st.src + st.src_pos); st.src_pos += 2;
            if ((uint16_t)(len ^ 0xFFFFu) != nlen) goto fail;
            if (st.src_pos + len > st.src_len || !inf_grow(&st, len)) goto fail;
            memcpy(st.dst + st.dst_pos, st.src + st.src_pos, len);
            st.src_pos += len;
            st.dst_pos += len;
        } else if (btype == 1 || btype == 2) {
            InfHuff lh, dh;
            if (btype == 1) {
                uint8_t ll[288], dl[32];
                int i;
                for (i = 0; i <= 143; i++) ll[i] = 8;
                for (i = 144; i <= 255; i++) ll[i] = 9;
                for (i = 256; i <= 279; i++) ll[i] = 7;
                for (i = 280; i <= 287; i++) ll[i] = 8;
                for (i = 0; i < 32; i++) dl[i] = 5;
                inf_build_huff(&lh, ll, 288);
                inf_build_huff(&dh, dl, 32);
            } else {
                int hlit  = (int)inf_bits(&st, 5) + 257;
                int hdist = (int)inf_bits(&st, 5) + 1;
                int hclen = (int)inf_bits(&st, 4) + 4;
                uint8_t cl[19], lens[320];
                InfHuff ch;
                int i, idx = 0;
                if (hlit > 286 || hdist > 30) goto fail;
                memset(cl, 0, sizeof(cl));
                for (i = 0; i < hclen; i++) cl[clord[i]] = (uint8_t)inf_bits(&st, 3);
                if (!inf_build_huff(&ch, cl, 19)) goto fail;
                while (idx < hlit + hdist) {
                    int sym = inf_decode_sym(&st, &ch);
                    if (sym < 0) goto fail;
                    if (sym < 16) {
                        lens[idx++] = (uint8_t)sym;
                    } else {
                        int rep = 0;
                        uint8_t val = 0;
                        if (sym == 16) {
                            if (idx == 0) goto fail;
                            val = lens[idx - 1];
                            rep = 3 + (int)inf_bits(&st, 2);
                        } else if (sym == 17) {
                            rep = 3 + (int)inf_bits(&st, 3);
                        } else {
                            rep = 11 + (int)inf_bits(&st, 7);
                        }
                        if (idx + rep > hlit + hdist) goto fail;
                        while (rep--) lens[idx++] = val;
                    }
                }
                if (!inf_build_huff(&lh, lens, hlit) || !inf_build_huff(&dh, lens + hlit, hdist)) goto fail;
            }
            for (;;) {
                int sym = inf_decode_sym(&st, &lh);
                if (sym < 0) goto fail;
                if (sym < 256) {
                    if (!inf_grow(&st, 1)) goto fail;
                    st.dst[st.dst_pos++] = (uint8_t)sym;
                } else if (sym == 256) {
                    break;
                } else {
                    int li = sym - 257, di;
                    size_t length, dist, k;
                    if (li < 0 || li >= 29) goto fail;
                    length = (size_t)lbase[li] + (size_t)inf_bits(&st, lextra[li]);
                    di = inf_decode_sym(&st, &dh);
                    if (di < 0 || di >= 30) goto fail;
                    dist = (size_t)dbase[di] + (size_t)inf_bits(&st, dextra[di]);
                    if (dist == 0 || dist > st.dst_pos || !inf_grow(&st, length)) goto fail;
                    for (k = 0; k < length; k++) {
                        st.dst[st.dst_pos] = st.dst[st.dst_pos - dist];
                        st.dst_pos++;
                    }
                }
            }
        } else {
            goto fail;
        }
    }
    *out_buf = st.dst ? st.dst : (uint8_t *)calloc(1, 1);
    *out_len = st.dst_pos;
    return 1;
fail:
    free(st.dst);
    return 0;
}

/* =========================================================================
 * UTF-8 / Helpers
 * ========================================================================= */

static char *tp_wide_to_utf8(const wchar_t *w, size_t *out_len)
{
    int need;
    char *u;
    if (!w || !w[0]) {
        u = (char *)calloc(1, 1);
        if (out_len) *out_len = 0;
        return u;
    }
    need = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    if (need <= 0) return NULL;
    u = (char *)malloc((size_t)need);
    if (!u) return NULL;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, u, need, NULL, NULL);
    if (out_len) *out_len = (size_t)(need - 1);
    return u;
}

static int tp_is_img_ext(const wchar_t *name)
{
    const wchar_t *dot = name ? wcsrchr(name, L'.') : NULL;
    if (!dot) return 0;
    return (_wcsicmp(dot, L".png") == 0 || _wcsicmp(dot, L".jpg") == 0 ||
            _wcsicmp(dot, L".jpeg") == 0 || _wcsicmp(dot, L".gif") == 0 ||
            _wcsicmp(dot, L".bmp") == 0 || _wcsicmp(dot, L".webp") == 0 ||
            _wcsicmp(dot, L".tif") == 0 || _wcsicmp(dot, L".tiff") == 0 ||
            _wcsicmp(dot, L".ico") == 0 || _wcsicmp(dot, L".svg") == 0 ||
            _wcsicmp(dot, L".avif") == 0 || _wcsicmp(dot, L".heic") == 0);
}

static void tp_doc_stem_from_filename(const wchar_t *fn, wchar_t *out, size_t cap)
{
    const wchar_t *dot;
    size_t len;
    if (!fn || !fn[0]) { wcsncpy(out, L"Untitled", cap - 1); out[cap - 1] = L'\0'; return; }
    dot = wcsrchr(fn, L'.');
    len = dot ? (size_t)(dot - fn) : wcslen(fn);
    if (len >= cap) len = cap - 1;
    memcpy(out, fn, len * sizeof(wchar_t));
    out[len] = L'\0';
}

/* =========================================================================
 * ZIP Store Writer (for .textpack export)
 * ========================================================================= */

typedef struct ZipWrEntry {
    char    *name;
    uint32_t crc;
    uint32_t size;
    uint32_t offset;
} ZipWrEntry;

typedef struct ZipWriter {
    FILE       *fp;
    ZipWrEntry *entries;
    int         cnt;
    int         cap;
} ZipWriter;

static int zw_add(ZipWriter *zw, const char *name_utf8, const uint8_t *data, size_t size)
{
    uint32_t crc, off;
    uint16_t nlen;
    if (!zw || !zw->fp || !name_utf8 || size > 0x7FFFFFFFu) return 0;
    if (zw->cnt >= zw->cap) {
        int nc = zw->cap ? zw->cap * 2 : 16;
        ZipWrEntry *ne = (ZipWrEntry *)realloc(zw->entries, (size_t)nc * sizeof(ZipWrEntry));
        if (!ne) return 0;
        zw->entries = ne;
        zw->cap = nc;
    }
    off = (uint32_t)ftell(zw->fp);
    crc = calc_crc32(data, size);
    nlen = (uint16_t)strlen(name_utf8);

    wr32(zw->fp, 0x04034B50u); /* Local file header */
    wr16(zw->fp, 20);          /* Version needed */
    wr16(zw->fp, 0x0800u);     /* UTF-8 filename flag */
    wr16(zw->fp, 0);           /* Method 0: Store */
    wr16(zw->fp, 0);           /* Mod time */
    wr16(zw->fp, 0x5821u);     /* Mod date */
    wr32(zw->fp, crc);
    wr32(zw->fp, (uint32_t)size);
    wr32(zw->fp, (uint32_t)size);
    wr16(zw->fp, nlen);
    wr16(zw->fp, 0);           /* Extra len */
    fwrite(name_utf8, 1, nlen, zw->fp);
    if (size > 0) fwrite(data, 1, size, zw->fp);

    zw->entries[zw->cnt].name = _strdup(name_utf8);
    zw->entries[zw->cnt].crc = crc;
    zw->entries[zw->cnt].size = (uint32_t)size;
    zw->entries[zw->cnt].offset = off;
    zw->cnt++;
    return 1;
}

static void zw_finish(ZipWriter *zw)
{
    uint32_t cd_off, cd_sz;
    int i;
    if (!zw || !zw->fp) return;
    cd_off = (uint32_t)ftell(zw->fp);
    for (i = 0; i < zw->cnt; i++) {
        uint16_t nlen = (uint16_t)strlen(zw->entries[i].name);
        wr32(zw->fp, 0x02014B50u); /* Central dir header */
        wr16(zw->fp, 20);
        wr16(zw->fp, 20);
        wr16(zw->fp, 0x0800u);
        wr16(zw->fp, 0);
        wr16(zw->fp, 0);
        wr16(zw->fp, 0x5821u);
        wr32(zw->fp, zw->entries[i].crc);
        wr32(zw->fp, zw->entries[i].size);
        wr32(zw->fp, zw->entries[i].size);
        wr16(zw->fp, nlen);
        wr16(zw->fp, 0);
        wr16(zw->fp, 0);
        wr16(zw->fp, 0);
        wr16(zw->fp, 0);
        wr32(zw->fp, 0);
        wr32(zw->fp, zw->entries[i].offset);
        fwrite(zw->entries[i].name, 1, nlen, zw->fp);
    }
    cd_sz = (uint32_t)ftell(zw->fp) - cd_off;
    wr32(zw->fp, 0x06054B50u); /* End of central dir */
    wr16(zw->fp, 0);
    wr16(zw->fp, 0);
    wr16(zw->fp, (uint16_t)zw->cnt);
    wr16(zw->fp, (uint16_t)zw->cnt);
    wr32(zw->fp, cd_sz);
    wr32(zw->fp, cd_off);
    wr16(zw->fp, 0);

    for (i = 0; i < zw->cnt; i++) free(zw->entries[i].name);
    free(zw->entries);
    fclose(zw->fp);
    memset(zw, 0, sizeof(*zw));
}

/* =========================================================================
 * Export: Single Page -> .textpack (TextBundle v2)
 * ========================================================================= */

static void wbuf_append(wchar_t **buf, size_t *len, size_t *cap, const wchar_t *s, size_t slen)
{
    if (*len + slen + 2 > *cap) {
        size_t nc = (*cap ? *cap * 2 : 1024);
        while (nc < *len + slen + 2) nc *= 2;
        *buf = (wchar_t *)realloc(*buf, nc * sizeof(wchar_t));
        *cap = nc;
    }
    if (*buf && slen > 0) {
        memcpy(*buf + *len, s, slen * sizeof(wchar_t));
        *len += slen;
        (*buf)[*len] = L'\0';
    }
}

/* Rewrite ./image/<doc>/<file> and ./_assets/<file> links to TextBundle assets/<file> */
static wchar_t *rewrite_links_for_textpack(const wchar_t *src)
{
    wchar_t *out = NULL;
    size_t len = 0, cap = 0;
    const wchar_t *p = src ? src : L"";

    while (*p) {
        /* 1. Markdown image ![alt](path) */
        if (p[0] == L'!' && p[1] == L'[') {
            const wchar_t *rb = wcschr(p + 2, L']');
            if (rb && rb[1] == L'(') {
                const wchar_t *rp = wcschr(rb + 2, L')');
                if (rp) {
                    const wchar_t *u = rb + 2;
                    size_t ulen = (size_t)(rp - u);
                    if ((ulen > 6 && (_wcsnicmp(u, L"./image/", 8) == 0 || _wcsnicmp(u, L"image/", 6) == 0 ||
                                      _wcsnicmp(u, L"./_assets/", 10) == 0 || _wcsnicmp(u, L"_assets/", 8) == 0 ||
                                      _wcsnicmp(u, L"./assets/", 9) == 0))) {
                        const wchar_t *slash = rp;
                        while (slash > u && slash[-1] != L'/' && slash[-1] != L'\\') slash--;
                        wbuf_append(&out, &len, &cap, p, (size_t)(rb + 2 - p));
                        wbuf_append(&out, &len, &cap, L"assets/", 7);
                        wbuf_append(&out, &len, &cap, slash, (size_t)(rp - slash));
                        wbuf_append(&out, &len, &cap, L")", 1);
                        p = rp + 1;
                        continue;
                    }
                }
            }
        }
        /* 2. Cosense image [./image/<doc>/<file>] or [./_assets/<file>] */
        if (p[0] == L'[' && (_wcsnicmp(p + 1, L"./image/", 8) == 0 || _wcsnicmp(p + 1, L"image/", 6) == 0 ||
                             _wcsnicmp(p + 1, L"./_assets/", 10) == 0 || _wcsnicmp(p + 1, L"_assets/", 8) == 0)) {
            const wchar_t *rb = wcschr(p + 1, L']');
            if (rb) {
                const wchar_t *u = p + 1;
                const wchar_t *slash = rb;
                while (slash > u && slash[-1] != L'/' && slash[-1] != L'\\') slash--;
                wbuf_append(&out, &len, &cap, L"![](assets/", 11);
                wbuf_append(&out, &len, &cap, slash, (size_t)(rb - slash));
                wbuf_append(&out, &len, &cap, L")", 1);
                p = rb + 1;
                continue;
            }
        }
        wbuf_append(&out, &len, &cap, p, 1);
        p++;
    }
    if (!out) out = (wchar_t *)calloc(1, sizeof(wchar_t));
    return out;
}

static void zw_add_dir_files(ZipWriter *zw, const wchar_t *dir_path, int *added_cnt)
{
    wchar_t pat[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE hf;

    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*", dir_path);
    pat[MAX_PATH * 2 - 1] = L'\0';
    hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;
    do {
        wchar_t full[MAX_PATH * 2];
        HANDLE h;
        LARGE_INTEGER fsz;
        uint8_t *raw;
        DWORD rd = 0;
        char *nu8;
        char zname[MAX_PATH * 3];
        int dup = 0, k;

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        nu8 = tp_wide_to_utf8(fd.cFileName, NULL);
        if (!nu8) continue;
        snprintf(zname, sizeof(zname), "assets/%s", nu8);
        free(nu8);

        for (k = 0; k < zw->cnt; k++) {
            if (_stricmp(zw->entries[k].name, zname) == 0) { dup = 1; break; }
        }
        if (dup) continue;

        _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", dir_path, fd.cFileName);
        full[MAX_PATH * 2 - 1] = L'\0';
        h = CreateFileW(full, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE) continue;
        if (GetFileSizeEx(h, &fsz) && fsz.QuadPart >= 0 && fsz.QuadPart <= 64LL * 1024LL * 1024LL) {
            raw = (uint8_t *)malloc((size_t)(fsz.QuadPart > 0 ? fsz.QuadPart : 1));
            if (raw) {
                if (fsz.QuadPart == 0 || ReadFile(h, raw, (DWORD)fsz.QuadPart, &rd, NULL)) {
                    if (zw_add(zw, zname, raw, rd)) (*added_cnt)++;
                }
                free(raw);
            }
        }
        CloseHandle(h);
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
}

int textpack_export_page(const CsStore *st, int page_idx, const wchar_t *out_path, int *out_asset_cnt)
{
    const CsPage *p;
    ZipWriter zw;
    wchar_t *rewritten = NULL;
    char *md_u8 = NULL;
    size_t md_len = 0;
    wchar_t stem[MAX_PATH], img_dir[MAX_PATH * 2], att_dir[MAX_PATH * 2];
    int acnt = 0;
    static const char kInfoJson[] =
        "{\n"
        "  \"version\": 2,\n"
        "  \"type\": \"net.daringfireball.markdown\",\n"
        "  \"transient\": false,\n"
        "  \"creatorIdentifier\": \"com.hopnote.app\"\n"
        "}\n";

    if (out_asset_cnt) *out_asset_cnt = 0;
    if (!st || page_idx < 0 || page_idx >= st->count || !out_path || !out_path[0])
        return 0;

    p = &st->pages[page_idx];
    memset(&zw, 0, sizeof(zw));
    zw.fp = _wfopen(out_path, L"wb");
    if (!zw.fp) return 0;

    rewritten = rewrite_links_for_textpack(p->body ? p->body : L"");
    md_u8 = tp_wide_to_utf8(rewritten ? rewritten : L"", &md_len);
    free(rewritten);
    if (!md_u8) { fclose(zw.fp); return 0; }

    zw_add(&zw, "info.json", (const uint8_t *)kInfoJson, sizeof(kInfoJson) - 1);
    zw_add(&zw, "text.md", (const uint8_t *)md_u8, md_len);
    free(md_u8);

    if (!st->is_vault) {
        tp_doc_stem_from_filename(p->filename, stem, MAX_PATH);
        _snwprintf(img_dir, MAX_PATH * 2 - 1, L"%ls\\image\\%ls", st->notes_dir, stem);
        img_dir[MAX_PATH * 2 - 1] = L'\0';
        zw_add_dir_files(&zw, img_dir, &acnt);

        _snwprintf(att_dir, MAX_PATH * 2 - 1, L"%ls\\assets\\%ls", st->notes_dir, stem);
        att_dir[MAX_PATH * 2 - 1] = L'\0';
        zw_add_dir_files(&zw, att_dir, &acnt);
    }

    zw_finish(&zw);
    if (out_asset_cnt) *out_asset_cnt = acnt;
    return 1;
}

/* =========================================================================
 * Import: .textpack / .mdz -> New Page + image/<doc>/ & assets/<doc>/
 * ========================================================================= */

typedef struct ZipRdEntry {
    char     name[MAX_PATH * 2];
    uint16_t method;
    uint32_t comp_sz;
    uint32_t uncomp_sz;
    uint32_t lfh_off;
} ZipRdEntry;

static int zip_extract_entry(const uint8_t *zbuf, size_t zlen, const ZipRdEntry *e, uint8_t **out_data, size_t *out_len)
{
    uint16_t nlen, elen;
    size_t data_off;
    if (!e || (size_t)e->lfh_off + 30 > zlen) return 0;
    if (rd32(zbuf + e->lfh_off) != 0x04034B50u) return 0;
    nlen = rd16(zbuf + e->lfh_off + 26);
    elen = rd16(zbuf + e->lfh_off + 28);
    data_off = (size_t)e->lfh_off + 30 + nlen + elen;
    if (data_off + e->comp_sz > zlen) return 0;

    if (e->method == 0) {
        uint8_t *buf = (uint8_t *)malloc((size_t)e->uncomp_sz + 1);
        if (!buf) return 0;
        if (e->uncomp_sz > 0) memcpy(buf, zbuf + data_off, e->uncomp_sz);
        buf[e->uncomp_sz] = 0;
        *out_data = buf;
        *out_len = e->uncomp_sz;
        return 1;
    } else if (e->method == 8) {
        size_t max_o = (size_t)e->uncomp_sz + 65536;
        if (max_o > 64ULL * 1024ULL * 1024ULL) max_o = 64ULL * 1024ULL * 1024ULL;
        return inflate_raw(zbuf + data_off, e->comp_sz, max_o, out_data, out_len);
    }
    return 0;
}

static wchar_t *rewrite_textpack_links_for_hopnote(const wchar_t *src, const wchar_t *doc_stem)
{
    wchar_t *out = NULL;
    size_t len = 0, cap = 0;
    const wchar_t *p = src ? src : L"";
    wchar_t prefix[MAX_PATH + 16];

    _snwprintf(prefix, MAX_PATH + 15, L"./image/%ls/", doc_stem);
    prefix[MAX_PATH + 15] = L'\0';

    while (*p) {
        if (p[0] == L'!' && p[1] == L'[') {
            const wchar_t *rb = wcschr(p + 2, L']');
            if (rb && rb[1] == L'(') {
                const wchar_t *rp = wcschr(rb + 2, L')');
                if (rp) {
                    const wchar_t *u = rb + 2;
                    if (_wcsnicmp(u, L"assets/", 7) == 0 || _wcsnicmp(u, L"./assets/", 9) == 0) {
                        const wchar_t *fname = (_wcsnicmp(u, L"./assets/", 9) == 0) ? (u + 9) : (u + 7);
                        wbuf_append(&out, &len, &cap, p, (size_t)(rb + 2 - p));
                        wbuf_append(&out, &len, &cap, prefix, wcslen(prefix));
                        wbuf_append(&out, &len, &cap, fname, (size_t)(rp - fname));
                        wbuf_append(&out, &len, &cap, L")", 1);
                        p = rp + 1;
                        continue;
                    }
                }
            }
        }
        wbuf_append(&out, &len, &cap, p, 1);
        p++;
    }
    if (!out) out = (wchar_t *)calloc(1, sizeof(wchar_t));
    return out;
}

int textpack_import_file(CsStore *st, const wchar_t *in_path, int *out_page_idx, int *out_asset_cnt)
{
    HANDLE h;
    LARGE_INTEGER fsz;
    uint8_t *zbuf = NULL;
    DWORD rd = 0;
    size_t zlen, eocd_pos = 0, cd_off, pos;
    uint16_t cd_cnt, i;
    ZipRdEntry *entries = NULL;
    int text_idx = -1, page_idx = -1, acnt = 0;
    uint8_t *md_raw = NULL;
    size_t md_len = 0;
    wchar_t *wbody = NULL, *rewritten = NULL;
    wchar_t title[CS_MAX_TITLE], uniq_title[CS_MAX_TITLE], stem[MAX_PATH];

    if (out_page_idx) *out_page_idx = -1;
    if (out_asset_cnt) *out_asset_cnt = 0;
    if (!st || !in_path || !in_path[0]) return 0;

    h = CreateFileW(in_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    if (!GetFileSizeEx(h, &fsz) || fsz.QuadPart < 22 || fsz.QuadPart > 128LL * 1024LL * 1024LL) {
        CloseHandle(h);
        return 0;
    }
    zlen = (size_t)fsz.QuadPart;
    zbuf = (uint8_t *)malloc(zlen);
    if (!zbuf) { CloseHandle(h); return 0; }
    if (!ReadFile(h, zbuf, (DWORD)zlen, &rd, NULL) || rd != zlen) {
        CloseHandle(h);
        free(zbuf);
        return 0;
    }
    CloseHandle(h);

    /* Find End of Central Directory (EOCD) */
    {
        size_t min_p = (zlen > 65557) ? (zlen - 65557) : 0;
        size_t p = zlen - 22;
        int found = 0;
        for (;;) {
            if (rd32(zbuf + p) == 0x06054B50u) { eocd_pos = p; found = 1; break; }
            if (p == min_p) break;
            p--;
        }
        if (!found) { free(zbuf); return 0; }
    }

    cd_cnt = rd16(zbuf + eocd_pos + 10);
    cd_off = rd32(zbuf + eocd_pos + 16);
    if (cd_cnt == 0 || cd_off >= zlen) { free(zbuf); return 0; }

    entries = (ZipRdEntry *)calloc(cd_cnt, sizeof(ZipRdEntry));
    if (!entries) { free(zbuf); return 0; }

    pos = cd_off;
    for (i = 0; i < cd_cnt; i++) {
        uint16_t nlen, elen, clen;
        size_t cl;
        if (pos + 46 > zlen || rd32(zbuf + pos) != 0x02014B50u) break;
        entries[i].method    = rd16(zbuf + pos + 10);
        entries[i].comp_sz   = rd32(zbuf + pos + 20);
        entries[i].uncomp_sz = rd32(zbuf + pos + 24);
        nlen = rd16(zbuf + pos + 28);
        elen = rd16(zbuf + pos + 30);
        clen = rd16(zbuf + pos + 32);
        entries[i].lfh_off   = rd32(zbuf + pos + 42);
        if (pos + 46 + nlen > zlen) break;
        cl = (nlen < sizeof(entries[i].name) - 1) ? nlen : (sizeof(entries[i].name) - 1);
        memcpy(entries[i].name, zbuf + pos + 46, cl);
        entries[i].name[cl] = '\0';
        pos += 46 + nlen + elen + clen;

        /* Prefer text.md / text.markdown / text.txt (at root or inside *.textbundle/) */
        {
            const char *base = strrchr(entries[i].name, '/');
            base = base ? (base + 1) : entries[i].name;
            if (strstr(entries[i].name, "__MACOSX/") == NULL && base[0] && base[0] != '.') {
                if (_stricmp(base, "text.md") == 0 || _stricmp(base, "text.markdown") == 0 ||
                    _stricmp(base, "text.txt") == 0) {
                    text_idx = (int)i;
                } else if (text_idx < 0) {
                    const char *dot = strrchr(base, '.');
                    if (dot && (_stricmp(dot, ".md") == 0 || _stricmp(dot, ".markdown") == 0 || _stricmp(dot, ".txt") == 0))
                        text_idx = (int)i;
                }
            }
        }
    }

    if (text_idx < 0 || !zip_extract_entry(zbuf, zlen, &entries[text_idx], &md_raw, &md_len)) {
        free(entries);
        free(zbuf);
        return 0;
    }

    wbody = cs_decode_text_auto((const char *)md_raw, md_len);
    free(md_raw);
    if (!wbody) { free(entries); free(zbuf); return 0; }

    /* Extract title from line 1 (or fallback to archive filename stem) */
    title[0] = L'\0';
    {
        const wchar_t *s = wbody;
        const wchar_t *eol = s;
        while (*s == L' ' || *s == L'\t' || *s == L'\r' || *s == L'\n') s++;
        eol = s;
        while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
        {
            const wchar_t *ts = s;
            size_t tl;
            while (ts < eol && *ts == L'#') ts++;
            if (ts > s && ts < eol && (*ts == L' ' || *ts == L'\t')) {
                while (ts < eol && (*ts == L' ' || *ts == L'\t')) ts++;
            } else {
                ts = s;
            }
            tl = (size_t)(eol - ts);
            if (tl >= CS_MAX_TITLE) tl = CS_MAX_TITLE - 1;
            memcpy(title, ts, tl * sizeof(wchar_t));
            title[tl] = L'\0';
            while (tl > 0 && (title[tl - 1] == L' ' || title[tl - 1] == L'\t')) title[--tl] = L'\0';
        }
        if (!title[0]) {
            const wchar_t *bn = wcsrchr(in_path, L'\\');
            const wchar_t *bn2 = wcsrchr(in_path, L'/');
            if (bn2 && (!bn || bn2 > bn)) bn = bn2;
            bn = bn ? (bn + 1) : in_path;
            tp_doc_stem_from_filename(bn, title, CS_MAX_TITLE);
        }
    }

    /* Unique title if collision */
    wcsncpy(uniq_title, title, CS_MAX_TITLE - 1);
    uniq_title[CS_MAX_TITLE - 1] = L'\0';
    {
        int suf = 2;
        while (cs_store_find(st, uniq_title) >= 0 && suf < 1000) {
            _snwprintf(uniq_title, CS_MAX_TITLE - 1, L"%ls (%d)", title, suf++);
            uniq_title[CS_MAX_TITLE - 1] = L'\0';
        }
    }

    page_idx = cs_store_create_or_open(st, uniq_title, L"");
    if (page_idx >= 0 && page_idx < st->count) {
        tp_doc_stem_from_filename(st->pages[page_idx].filename, stem, MAX_PATH);
        rewritten = rewrite_textpack_links_for_hopnote(wbody, stem);

        /* Unpack assets/ entries into image/<stem>/ (images) or assets/<stem>/ (attachments) */
        if (!st->is_vault) {
            wchar_t img_root[MAX_PATH * 2], img_dir[MAX_PATH * 2];
            wchar_t att_root[MAX_PATH * 2], att_dir[MAX_PATH * 2];
            _snwprintf(img_root, MAX_PATH * 2 - 1, L"%ls\\image", st->notes_dir); img_root[MAX_PATH * 2 - 1] = L'\0';
            _snwprintf(img_dir,  MAX_PATH * 2 - 1, L"%ls\\%ls", img_root, stem);  img_dir[MAX_PATH * 2 - 1]  = L'\0';
            _snwprintf(att_root, MAX_PATH * 2 - 1, L"%ls\\assets", st->notes_dir); att_root[MAX_PATH * 2 - 1] = L'\0';
            _snwprintf(att_dir,  MAX_PATH * 2 - 1, L"%ls\\%ls", att_root, stem);  att_dir[MAX_PATH * 2 - 1]  = L'\0';

            for (i = 0; i < cd_cnt; i++) {
                const char *ap = strstr(entries[i].name, "assets/");
                const char *fname;
                uint8_t *adata = NULL;
                size_t alen = 0;
                wchar_t wname[MAX_PATH], dst[MAX_PATH * 2];
                int nlen;
                FILE *fp;

                if (!ap || strstr(entries[i].name, "__MACOSX/") != NULL) continue;
                fname = ap + 7;
                if (!fname[0] || fname[strlen(fname) - 1] == '/') continue;
                /* Flatten nested path under assets/ to basename to prevent path traversal */
                {
                    const char *ls = strrchr(fname, '/');
                    if (ls) fname = ls + 1;
                }
                if (!fname[0] || fname[0] == '.') continue;
                if (!zip_extract_entry(zbuf, zlen, &entries[i], &adata, &alen)) continue;

                nlen = MultiByteToWideChar(CP_UTF8, 0, fname, -1, wname, MAX_PATH);
                if (nlen <= 0) nlen = MultiByteToWideChar(CP_ACP, 0, fname, -1, wname, MAX_PATH);
                if (nlen > 0) {
                    if (tp_is_img_ext(wname)) {
                        CreateDirectoryW(img_root, NULL);
                        CreateDirectoryW(img_dir, NULL);
                        _snwprintf(dst, MAX_PATH * 2 - 1, L"%ls\\%ls", img_dir, wname);
                    } else {
                        CreateDirectoryW(att_root, NULL);
                        CreateDirectoryW(att_dir, NULL);
                        _snwprintf(dst, MAX_PATH * 2 - 1, L"%ls\\%ls", att_dir, wname);
                    }
                    dst[MAX_PATH * 2 - 1] = L'\0';
                    fp = _wfopen(dst, L"wb");
                    if (fp) {
                        if (alen > 0) fwrite(adata, 1, alen, fp);
                        fclose(fp);
                        acnt++;
                    }
                }
                free(adata);
            }
        }

        cs_store_save_page(st, page_idx, rewritten ? rewritten : wbody);
        free(rewritten);
    }

    free(wbody);
    free(entries);
    free(zbuf);
    if (out_page_idx) *out_page_idx = page_idx;
    if (out_asset_cnt) *out_asset_cnt = acnt;
    return (page_idx >= 0) ? 1 : 0;
}
