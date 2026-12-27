#include "susie_img.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <stdint.h>

#define MAX_SUSIE_PLUGINS 64

typedef int (WINAPI *PFN_GetPluginInfo)(int infono, LPSTR buf, int buflen);
typedef int (WINAPI *PFN_IsSupported)(LPCSTR filename, void *dw);
typedef int (WINAPI *PFN_IsSupportedW)(LPCWSTR filename, void *dw);
typedef int (WINAPI *PFN_GetPicture)(LPCSTR buf, LONG_PTR len, unsigned int flag,
                                     HLOCAL *pHBInfo, HLOCAL *pHBm,
                                     void *lpPrgressCallback, LONG_PTR lData);
typedef int (WINAPI *PFN_GetPictureW)(LPCWSTR buf, LONG_PTR len, unsigned int flag,
                                      HLOCAL *pHBInfo, HLOCAL *pHBm,
                                      void *lpPrgressCallback, LONG_PTR lData);

typedef struct SusiePlugin {
    HMODULE           hmod;
    PFN_GetPluginInfo get_info;
    PFN_IsSupported   is_sup_a;
    PFN_IsSupportedW  is_sup_w;
    PFN_GetPicture    get_pic_a;
    PFN_GetPictureW   get_pic_w;
    wchar_t           exts[512]; /* lowercase semicolon-separated e.g. ";.pic;.mag;" */
} SusiePlugin;

static SusiePlugin g_plugins[MAX_SUSIE_PLUGINS];
static int         g_plugin_cnt = 0;

static void parse_ext_mask(const char *mask, wchar_t *out, size_t cap)
{
    const char *p = mask;
    size_t len = wcslen(out);
    while (*p) {
        const char *dot;
        while (*p && (*p == ' ' || *p == ';' || *p == ',' || *p == '*')) p++;
        if (!*p) break;
        dot = p;
        while (*p && *p != ';' && *p != ',' && *p != ' ') p++;
        if (*dot == '.') {
            size_t slen = (size_t)(p - dot);
            if (slen > 1 && slen < 24 && len + slen + 2 < cap) {
                size_t k;
                if (len == 0) out[len++] = L';';
                for (k = 0; k < slen; k++)
                    out[len++] = (wchar_t)towlower((wint_t)(unsigned char)dot[k]);
                out[len++] = L';';
                out[len] = L'\0';
            }
        }
    }
}

static void load_plugins_from_dir(const wchar_t *dir)
{
    wchar_t pat[MAX_PATH * 2], full[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE hf;

    if (!dir || !dir[0]) return;
    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*.sph", dir);
    pat[MAX_PATH * 2 - 1] = L'\0';

    hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;

    do {
        HMODULE hm;
        PFN_GetPluginInfo pInfo;
        PFN_GetPicture pPicA;
        PFN_GetPictureW pPicW;
        char ver[16];

        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (g_plugin_cnt >= MAX_SUSIE_PLUGINS) break;

        _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", dir, fd.cFileName);
        full[MAX_PATH * 2 - 1] = L'\0';

        hm = LoadLibraryW(full);
        if (!hm) continue;

        pInfo = (PFN_GetPluginInfo)GetProcAddress(hm, "GetPluginInfo");
        pPicA = (PFN_GetPicture)GetProcAddress(hm, "GetPicture");
        pPicW = (PFN_GetPictureW)GetProcAddress(hm, "GetPictureW");

        if (!pInfo || (!pPicA && !pPicW)) {
            FreeLibrary(hm);
            continue;
        }
        ver[0] = '\0';
        pInfo(0, ver, (int)sizeof(ver));
        /* Only 00IN (image import) plugins */
        if (strncmp(ver, "00IN", 4) != 0) {
            FreeLibrary(hm);
            continue;
        }

        {
            SusiePlugin *sp = &g_plugins[g_plugin_cnt++];
            int idx;
            memset(sp, 0, sizeof(*sp));
            sp->hmod = hm;
            sp->get_info = pInfo;
            sp->is_sup_a = (PFN_IsSupported)GetProcAddress(hm, "IsSupported");
            sp->is_sup_w = (PFN_IsSupportedW)GetProcAddress(hm, "IsSupportedW");
            sp->get_pic_a = pPicA;
            sp->get_pic_w = pPicW;
            for (idx = 2; idx < 64; idx += 2) {
                char mask[256];
                mask[0] = '\0';
                if (pInfo(idx, mask, (int)sizeof(mask)) <= 0 || !mask[0]) break;
                parse_ext_mask(mask, sp->exts, 512);
            }
        }
    } while (FindNextFileW(hf, &fd));

    FindClose(hf);
}

void susie_shutdown(void)
{
    int i;
    for (i = 0; i < g_plugin_cnt; i++) {
        if (g_plugins[i].hmod) FreeLibrary(g_plugins[i].hmod);
    }
    memset(g_plugins, 0, sizeof(g_plugins));
    g_plugin_cnt = 0;
}

void susie_init(const wchar_t *exe_dir, const wchar_t *extra_dir)
{
    wchar_t sub[MAX_PATH * 2];
    susie_shutdown();
    if (exe_dir && exe_dir[0]) {
        load_plugins_from_dir(exe_dir);
        _snwprintf(sub, MAX_PATH * 2 - 1, L"%ls\\susie", exe_dir);
        sub[MAX_PATH * 2 - 1] = L'\0';
        load_plugins_from_dir(sub);
    }
    if (extra_dir && extra_dir[0]) {
        load_plugins_from_dir(extra_dir);
    }
}

int susie_plugin_count(void)
{
    return g_plugin_cnt;
}

int susie_is_ext_supported(const wchar_t *ext)
{
    wchar_t needle[32];
    size_t i, n;
    int p;
    if (!ext || ext[0] != L'.' || g_plugin_cnt == 0) return 0;
    n = wcslen(ext);
    if (n < 2 || n > 24) return 0;
    needle[0] = L';';
    for (i = 0; i < n; i++) needle[1 + i] = (wchar_t)towlower(ext[i]);
    needle[1 + n] = L';';
    needle[2 + n] = L'\0';
    for (p = 0; p < g_plugin_cnt; p++) {
        if (wcsstr(g_plugins[p].exts, needle) != NULL)
            return 1;
    }
    return 0;
}

static HBITMAP dib_to_scaled_hbitmap(const BITMAPINFO *bmi_src, const void *bits_src,
                                     int max_w, int max_h, int *out_w, int *out_h)
{
    int sw, sh, tw, th;
    BITMAPINFO bmi_dst;
    void *dst_bits = NULL;
    HDC hdc, hmem;
    HBITMAP hbm;
    HGDIOBJ old;

    if (!bmi_src || !bits_src) return NULL;
    sw = bmi_src->bmiHeader.biWidth;
    sh = bmi_src->bmiHeader.biHeight;
    if (sh < 0) sh = -sh;
    if (sw <= 0 || sh <= 0 || sw > 32768 || sh > 32768) return NULL;

    tw = sw;
    th = sh;
    if (max_w > 0 && tw > max_w) {
        th = (int)((int64_t)th * max_w / tw);
        tw = max_w;
    }
    if (max_h > 0 && th > max_h) {
        tw = (int)((int64_t)tw * max_h / th);
        th = max_h;
    }
    if (tw < 1) tw = 1;
    if (th < 1) th = 1;

    memset(&bmi_dst, 0, sizeof(bmi_dst));
    bmi_dst.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi_dst.bmiHeader.biWidth = tw;
    bmi_dst.bmiHeader.biHeight = -th;
    bmi_dst.bmiHeader.biPlanes = 1;
    bmi_dst.bmiHeader.biBitCount = 32;
    bmi_dst.bmiHeader.biCompression = BI_RGB;

    hdc = GetDC(NULL);
    hbm = CreateDIBSection(hdc, &bmi_dst, DIB_RGB_COLORS, &dst_bits, NULL, 0);
    if (!hbm || !dst_bits) {
        if (hbm) DeleteObject(hbm);
        ReleaseDC(NULL, hdc);
        return NULL;
    }

    hmem = CreateCompatibleDC(hdc);
    old = SelectObject(hmem, hbm);
    SetStretchBltMode(hmem, HALFTONE);
    SetBrushOrgEx(hmem, 0, 0, NULL);
    StretchDIBits(hmem, 0, 0, tw, th, 0, 0, sw, sh, bits_src, bmi_src, DIB_RGB_COLORS, SRCCOPY);
    SelectObject(hmem, old);
    DeleteDC(hmem);
    ReleaseDC(NULL, hdc);

    if (out_w) *out_w = tw;
    if (out_h) *out_h = th;
    return hbm;
}

HBITMAP susie_load_image_hbitmap(const wchar_t *full_path, int max_w, int max_h, int *out_w, int *out_h)
{
    unsigned char hdr[2048];
    DWORD read_bytes = 0;
    HANDLE hf;
    char path_a[MAX_PATH * 2];
    int i;

    if (!full_path || !full_path[0] || g_plugin_cnt == 0) return NULL;

    memset(hdr, 0, sizeof(hdr));
    hf = CreateFileW(full_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                     NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return NULL;
    ReadFile(hf, hdr, sizeof(hdr), &read_bytes, NULL);
    CloseHandle(hf);
    if (read_bytes == 0) return NULL;

    path_a[0] = '\0';
    WideCharToMultiByte(CP_ACP, 0, full_path, -1, path_a, (int)sizeof(path_a), NULL, NULL);

    for (i = 0; i < g_plugin_cnt; i++) {
        SusiePlugin *sp = &g_plugins[i];
        int sup = 0;
        HLOCAL hInfo = NULL, hBm = NULL;
        int rc = -1;

        if (sp->is_sup_w)      sup = sp->is_sup_w(full_path, (void *)hdr);
        else if (sp->is_sup_a) sup = sp->is_sup_a(path_a, (void *)hdr);
        if (!sup) continue;

        if (sp->get_pic_w)
            rc = sp->get_pic_w(full_path, 0, 0, &hInfo, &hBm, NULL, 0);
        else if (sp->get_pic_a && path_a[0])
            rc = sp->get_pic_a(path_a, 0, 0, &hInfo, &hBm, NULL, 0);

        if (rc == 0 && hInfo && hBm) {
            const BITMAPINFO *bmi = (const BITMAPINFO *)LocalLock(hInfo);
            const void *bits = LocalLock(hBm);
            HBITMAP hbm = dib_to_scaled_hbitmap(bmi, bits, max_w, max_h, out_w, out_h);
            LocalUnlock(hBm);
            LocalUnlock(hInfo);
            LocalFree(hBm);
            LocalFree(hInfo);
            if (hbm) return hbm;
        } else {
            if (hInfo) LocalFree(hInfo);
            if (hBm)   LocalFree(hBm);
        }
    }
    return NULL;
}
