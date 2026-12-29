#define WIN32_LEAN_AND_MEAN
#include "vault.h"
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifndef BCRYPT_USE_SYSTEM_PREFERRED_RNG
#define BCRYPT_USE_SYSTEM_PREFERRED_RNG 0x00000002
#endif

static void vault_path_for(const wchar_t *notes_dir, wchar_t *out, size_t cap)
{
    _snwprintf(out, cap - 1, L"%ls\\_vault.hnv", notes_dir);
    out[cap - 1] = L'\0';
}

int hn_vault_exists(const wchar_t *notes_dir)
{
    wchar_t path[MAX_PATH * 2];
    DWORD attr;
    if (!notes_dir || !notes_dir[0]) return 0;
    vault_path_for(notes_dir, path, MAX_PATH * 2);
    attr = GetFileAttributesW(path);
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : 0;
}

int hn_vault_random_bytes(uint8_t *buf, size_t len)
{
    if (!buf || len == 0) return 0;
    return (BCryptGenRandom(NULL, buf, (ULONG)len, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0) ? 1 : 0;
}

static char *v_wide_to_utf8(const wchar_t *w, size_t *out_len)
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
    if (out_len) *out_len = (size_t)(need - 1);
    return s;
}

static wchar_t *v_utf8_to_wide(const char *s, size_t slen)
{
    int need;
    wchar_t *w;
    if (!s || slen == 0) return (wchar_t *)calloc(1, sizeof(wchar_t));
    need = MultiByteToWideChar(CP_UTF8, 0, s, (int)slen, NULL, 0);
    if (need <= 0) return (wchar_t *)calloc(1, sizeof(wchar_t));
    w = (wchar_t *)malloc((size_t)(need + 1) * sizeof(wchar_t));
    if (!w) return NULL;
    MultiByteToWideChar(CP_UTF8, 0, s, (int)slen, w, need);
    w[need] = L'\0';
    return w;
}

int hn_vault_derive_key(const wchar_t *password, const uint8_t salt[HN_VAULT_SALT_LEN],
                        uint32_t iterations, uint8_t out_key[HN_VAULT_KEY_LEN])
{
    BCRYPT_ALG_HANDLE hAlg = NULL;
    char *pw_u8 = NULL;
    size_t pw_len = 0;
    NTSTATUS st;
    int ok = 0;

    if (!password || !salt || !out_key || iterations < 1000) return 0;
    pw_u8 = v_wide_to_utf8(password, &pw_len);
    if (!pw_u8) return 0;

    st = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if (st == 0 && hAlg) {
        st = BCryptDeriveKeyPBKDF2(hAlg, (PUCHAR)pw_u8, (ULONG)pw_len,
                                   (PUCHAR)salt, HN_VAULT_SALT_LEN,
                                   (ULONGLONG)iterations,
                                   (PUCHAR)out_key, HN_VAULT_KEY_LEN, 0);
        if (st == 0) ok = 1;
        BCryptCloseAlgorithmProvider(hAlg, 0);
    }

    SecureZeroMemory(pw_u8, pw_len + 1);
    free(pw_u8);
    return ok;
}

static int aes_gcm_crypt(
    int encrypt,
    const uint8_t key[HN_VAULT_KEY_LEN],
    const uint8_t nonce[HN_VAULT_NONCE_LEN],
    const uint8_t *in_buf, size_t in_len,
    uint8_t *out_buf,
    uint8_t tag[HN_VAULT_TAG_LEN])
{
    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_KEY_HANDLE hKey = NULL;
    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO ainfo;
    ULONG out_cb = 0;
    NTSTATUS st;
    int ok = 0;
    static const uint8_t aad[8] = { 'H','N','V','L','T','0','0','1' };

    st = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_AES_ALGORITHM, NULL, 0);
    if (st != 0 || !hAlg) return 0;

    st = BCryptSetProperty(hAlg, BCRYPT_CHAINING_MODE,
                           (PUCHAR)BCRYPT_CHAIN_MODE_GCM,
                           (ULONG)sizeof(BCRYPT_CHAIN_MODE_GCM), 0);
    if (st == 0) {
        st = BCryptGenerateSymmetricKey(hAlg, &hKey, NULL, 0, (PUCHAR)key, HN_VAULT_KEY_LEN, 0);
        if (st == 0 && hKey) {
            BCRYPT_INIT_AUTH_MODE_INFO(ainfo);
            ainfo.pbNonce = (PUCHAR)nonce;
            ainfo.cbNonce = HN_VAULT_NONCE_LEN;
            ainfo.pbAuthData = (PUCHAR)aad;
            ainfo.cbAuthData = sizeof(aad);
            ainfo.pbTag = (PUCHAR)tag;
            ainfo.cbTag = HN_VAULT_TAG_LEN;

            if (encrypt) {
                st = BCryptEncrypt(hKey, (PUCHAR)in_buf, (ULONG)in_len, &ainfo,
                                   NULL, 0, out_buf, (ULONG)in_len, &out_cb, 0);
            } else {
                st = BCryptDecrypt(hKey, (PUCHAR)in_buf, (ULONG)in_len, &ainfo,
                                   NULL, 0, out_buf, (ULONG)in_len, &out_cb, 0);
            }
            if (st == 0 && out_cb == (ULONG)in_len) ok = 1;
            BCryptDestroyKey(hKey);
        }
    }
    BCryptCloseAlgorithmProvider(hAlg, 0);
    return ok;
}

typedef struct VBuf {
    uint8_t *data;
    size_t   len;
    size_t   cap;
} VBuf;

static int vbuf_append(VBuf *b, const void *src, size_t n)
{
    if (n == 0) return 1;
    if (b->len + n > b->cap) {
        size_t ncap = b->cap ? b->cap * 2 : 4096;
        uint8_t *nd;
        while (ncap < b->len + n) ncap *= 2;
        nd = (uint8_t *)realloc(b->data, ncap);
        if (!nd) return 0;
        b->data = nd;
        b->cap = ncap;
    }
    memcpy(b->data + b->len, src, n);
    b->len += n;
    return 1;
}

static int vbuf_u32(VBuf *b, uint32_t v)
{
    uint8_t le[4] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF),
                      (uint8_t)((v >> 16) & 0xFF), (uint8_t)((v >> 24) & 0xFF) };
    return vbuf_append(b, le, 4);
}

static int vbuf_i64(VBuf *b, int64_t v)
{
    uint64_t u = (uint64_t)v;
    uint8_t le[8];
    int i;
    for (i = 0; i < 8; i++) le[i] = (uint8_t)((u >> (i * 8)) & 0xFF);
    return vbuf_append(b, le, 8);
}

static uint32_t rd_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int64_t rd_i64(const uint8_t *p)
{
    uint64_t u = 0;
    int i;
    for (i = 0; i < 8; i++) u |= ((uint64_t)p[i] << (i * 8));
    return (int64_t)u;
}

int hn_vault_save(const CsStore *st)
{
    VBuf plain = { 0, 0, 0 };
    uint8_t nonce[HN_VAULT_NONCE_LEN];
    uint8_t tag[HN_VAULT_TAG_LEN];
    uint8_t *cipher = NULL;
    wchar_t vpath[MAX_PATH * 2], tmp_path[MAX_PATH * 2];
    FILE *fp = NULL;
    int i, ok = 0;

    if (!st || !st->is_vault) return 0;

    if (!vbuf_u32(&plain, (uint32_t)st->count)) goto done;
    for (i = 0; i < st->count; i++) {
        const CsPage *p = &st->pages[i];
        size_t tlen = 0, blen = 0;
        char *tu8 = v_wide_to_utf8(p->title, &tlen);
        char *bu8 = v_wide_to_utf8(p->body ? p->body : L"", &blen);
        if (!tu8 || !bu8) { free(tu8); free(bu8); goto done; }
        if (!vbuf_u32(&plain, (uint32_t)tlen) || !vbuf_append(&plain, tu8, tlen) ||
            !vbuf_u32(&plain, (uint32_t)blen) || !vbuf_append(&plain, bu8, blen) ||
            !vbuf_i64(&plain, p->created) || !vbuf_i64(&plain, p->updated) ||
            !vbuf_i64(&plain, p->last_accessed) || !vbuf_u32(&plain, (uint32_t)(p->pinned ? 1 : 0))) {
            SecureZeroMemory(tu8, tlen + 1);
            SecureZeroMemory(bu8, blen + 1);
            free(tu8); free(bu8);
            goto done;
        }
        SecureZeroMemory(tu8, tlen + 1);
        SecureZeroMemory(bu8, blen + 1);
        free(tu8); free(bu8);
    }

    if (!hn_vault_random_bytes(nonce, HN_VAULT_NONCE_LEN)) goto done;
    cipher = (uint8_t *)malloc(plain.len ? plain.len : 1);
    if (!cipher) goto done;

    memset(tag, 0, sizeof(tag));
    if (!aes_gcm_crypt(1, st->vault_key, nonce, plain.data, plain.len, cipher, tag))
        goto done;

    CreateDirectoryW(st->notes_dir, NULL);
    vault_path_for(st->notes_dir, vpath, MAX_PATH * 2);
    _snwprintf(tmp_path, MAX_PATH * 2 - 1, L"%ls.tmp", vpath);
    tmp_path[MAX_PATH * 2 - 1] = L'\0';

    fp = _wfopen(tmp_path, L"wb");
    if (!fp) goto done;
    {
        uint8_t it_le[4] = {
            (uint8_t)(st->vault_iters & 0xFF), (uint8_t)((st->vault_iters >> 8) & 0xFF),
            (uint8_t)((st->vault_iters >> 16) & 0xFF), (uint8_t)((st->vault_iters >> 24) & 0xFF)
        };
        if (fwrite(HN_VAULT_MAGIC, 1, 8, fp) == 8 &&
            fwrite(it_le, 1, 4, fp) == 4 &&
            fwrite(st->vault_salt, 1, HN_VAULT_SALT_LEN, fp) == HN_VAULT_SALT_LEN &&
            fwrite(nonce, 1, HN_VAULT_NONCE_LEN, fp) == HN_VAULT_NONCE_LEN &&
            fwrite(tag, 1, HN_VAULT_TAG_LEN, fp) == HN_VAULT_TAG_LEN &&
            (plain.len == 0 || fwrite(cipher, 1, plain.len, fp) == plain.len)) {
            ok = 1;
        }
    }
    fclose(fp);
    fp = NULL;

    if (ok) {
        if (!MoveFileExW(tmp_path, vpath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            DeleteFileW(tmp_path);
            ok = 0;
        }
    } else {
        DeleteFileW(tmp_path);
    }

done:
    if (plain.data) {
        SecureZeroMemory(plain.data, plain.cap);
        free(plain.data);
    }
    free(cipher);
    return ok;
}

static int vault_load_with_key(CsStore *st, const wchar_t *vpath, const uint8_t key[HN_VAULT_KEY_LEN])
{
    FILE *fp;
    long fsz;
    uint8_t *raw = NULL, *plain = NULL;
    size_t hdr_len = 8 + 4 + HN_VAULT_SALT_LEN + HN_VAULT_NONCE_LEN + HN_VAULT_TAG_LEN;
    size_t ct_len, off;
    uint8_t tag[HN_VAULT_TAG_LEN];
    uint32_t page_cnt, i;
    int ok = 0;

    fp = _wfopen(vpath, L"rb");
    if (!fp) return 0;
    fseek(fp, 0, SEEK_END);
    fsz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (fsz < (long)hdr_len || fsz > (64L << 20)) {
        fclose(fp);
        return 0;
    }
    raw = (uint8_t *)malloc((size_t)fsz);
    if (!raw || fread(raw, 1, (size_t)fsz, fp) != (size_t)fsz) {
        free(raw);
        fclose(fp);
        return 0;
    }
    fclose(fp);

    if (memcmp(raw, HN_VAULT_MAGIC, 8) != 0) {
        free(raw);
        return 0;
    }

    ct_len = (size_t)fsz - hdr_len;
    plain = (uint8_t *)malloc(ct_len ? ct_len : 1);
    if (!plain) { free(raw); return 0; }

    memcpy(tag, raw + 8 + 4 + HN_VAULT_SALT_LEN + HN_VAULT_NONCE_LEN, HN_VAULT_TAG_LEN);
    if (!aes_gcm_crypt(0, key, raw + 8 + 4 + HN_VAULT_SALT_LEN, raw + hdr_len, ct_len, plain, tag)) {
        SecureZeroMemory(plain, ct_len ? ct_len : 1);
        free(plain);
        free(raw);
        return 0;
    }

    if (ct_len < 4) goto done;
    page_cnt = rd_u32(plain);
    if (page_cnt > 100000) goto done;
    off = 4;

    /* Clear existing in-memory pages */
    cs_store_clear_pages(st);

    for (i = 0; i < page_cnt; i++) {
        uint32_t tlen, blen, pinned;
        int64_t created, updated, accessed;
        wchar_t *wtitle, *wbody;
        if (off + 4 > ct_len) goto done;
        tlen = rd_u32(plain + off); off += 4;
        if (off + tlen + 4 > ct_len) goto done;
        wtitle = v_utf8_to_wide((const char *)(plain + off), tlen); off += tlen;
        blen = rd_u32(plain + off); off += 4;
        if (off + blen + 28 > ct_len) { free(wtitle); goto done; }
        wbody = v_utf8_to_wide((const char *)(plain + off), blen); off += blen;
        created  = rd_i64(plain + off); off += 8;
        updated  = rd_i64(plain + off); off += 8;
        accessed = rd_i64(plain + off); off += 8;
        pinned   = rd_u32(plain + off); off += 4;

        cs_store_append_memory_page(st, wtitle, wbody, created, updated, accessed, pinned ? 1 : 0);
        if (wtitle) { SecureZeroMemory(wtitle, (wcslen(wtitle) + 1) * sizeof(wchar_t)); free(wtitle); }
        if (wbody)  { SecureZeroMemory(wbody, (wcslen(wbody) + 1) * sizeof(wchar_t)); free(wbody); }
    }

    cs_store_rebuild_backlinks(st);
    ok = 1;

done:
    SecureZeroMemory(plain, ct_len ? ct_len : 1);
    free(plain);
    free(raw);
    return ok;
}

int hn_vault_create(CsStore *st, const wchar_t *notes_dir, const wchar_t *password)
{
    uint8_t salt[HN_VAULT_SALT_LEN];
    uint8_t key[HN_VAULT_KEY_LEN];

    if (!st || !notes_dir || !notes_dir[0] || !password || !password[0]) return 0;
    if (!hn_vault_random_bytes(salt, HN_VAULT_SALT_LEN)) return 0;
    if (!hn_vault_derive_key(password, salt, HN_VAULT_ITERS, key)) return 0;

    cs_store_init(st, notes_dir);
    st->is_vault = 1;
    st->vault_iters = HN_VAULT_ITERS;
    memcpy(st->vault_salt, salt, HN_VAULT_SALT_LEN);
    memcpy(st->vault_key, key, HN_VAULT_KEY_LEN);
    SecureZeroMemory(key, sizeof(key));

    return hn_vault_save(st);
}

int hn_vault_open(CsStore *st, const wchar_t *notes_dir, const wchar_t *password)
{
    wchar_t vpath[MAX_PATH * 2];
    FILE *fp;
    uint8_t hdr[8 + 4 + HN_VAULT_SALT_LEN];
    uint32_t iters;
    uint8_t key[HN_VAULT_KEY_LEN];

    if (!st || !notes_dir || !notes_dir[0] || !password || !password[0]) return 0;
    vault_path_for(notes_dir, vpath, MAX_PATH * 2);
    fp = _wfopen(vpath, L"rb");
    if (!fp) return 0;
    if (fread(hdr, 1, sizeof(hdr), fp) != sizeof(hdr)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    if (memcmp(hdr, HN_VAULT_MAGIC, 8) != 0) return 0;

    iters = rd_u32(hdr + 8);
    if (iters < 1000 || iters > 5000000) return 0;
    if (!hn_vault_derive_key(password, hdr + 12, iters, key)) return 0;

    cs_store_init(st, notes_dir);
    st->is_vault = 1;
    st->vault_iters = iters;
    memcpy(st->vault_salt, hdr + 12, HN_VAULT_SALT_LEN);
    memcpy(st->vault_key, key, HN_VAULT_KEY_LEN);

    if (!vault_load_with_key(st, vpath, key)) {
        SecureZeroMemory(key, sizeof(key));
        SecureZeroMemory(st->vault_key, sizeof(st->vault_key));
        st->is_vault = 0;
        return 0;
    }
    SecureZeroMemory(key, sizeof(key));
    return 1;
}

int hn_vault_reload(CsStore *st)
{
    wchar_t vpath[MAX_PATH * 2];
    if (!st || !st->is_vault) return 0;
    vault_path_for(st->notes_dir, vpath, MAX_PATH * 2);
    return vault_load_with_key(st, vpath, st->vault_key);
}
