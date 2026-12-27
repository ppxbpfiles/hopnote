#define WIN32_LEAN_AND_MEAN
#include "store.h"
#include "render.h"
#include "db_cache.h"
#include "susie_img.h"
#include "ext_search.h"
#include "version_info.h"
#include <commctrl.h>

#ifndef HOPNOTE_VERSION
#define HOPNOTE_VERSION "v0.1.0"
#endif
#ifndef HOPNOTE_BUILD_DATE
#define HOPNOTE_BUILD_DATE "unknown"
#endif
#define HN_W2(x) L##x
#define HN_W(x)  HN_W2(x)
#include <commdlg.h>
#include <richedit.h>
#include <shellapi.h>
#include <shlobj.h>
#include <objbase.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <time.h>

#define APP_TITLE       L"HopNote"
#define TIMER_AUTOSAVE  1
#define TIMER_STYLE     2
#define TOOLBAR_H       34
#define FMTBAR_H        30
#define STATUSBAR_H     22
#define HOPS_PANEL_H    150
#define WM_TRAYICON     (WM_APP + 10)
#ifndef WM_CLIPBOARDUPDATE
#define WM_CLIPBOARDUPDATE 0x031D
#endif
#define HOTKEY_SCRAP    1
#define HOTKEY_PAD      2

enum {
    IDC_BTN_HOME   = 1001,
    IDC_BTN_BACK   = 1002,
    IDC_BTN_FWD    = 1003,
    IDC_EDIT_SRCH  = 1004,
    IDC_CMB_SORT   = 1005,
    IDC_BTN_NEW    = 1006,
    IDC_BTN_IMG    = 1011,
    IDC_BTN_GREP   = 1013,
    IDC_BTN_FILER  = 1015,
    IDC_BTN_HOWM   = 1016,
    IDC_BTN_TREE   = 1017,
    IDC_BTN_CLIP   = 1018,
    IDC_BTN_PAD    = 1019,
    IDC_CMB_PROJ   = 1014,
    IDC_BTN_VIEW   = 1007,
    IDC_BTN_PIN    = 1008,
    IDC_BTN_THEME  = 1009,
    IDC_STATUS     = 1012,
    IDC_EDITOR     = 1020,
    IDC_AC_LIST    = 1021,
    IDC_TREE       = 1022,

    /* Grep window controls */
    IDC_GREP_EDIT   = 1050,
    IDC_GREP_CASE   = 1051,
    IDC_GREP_STAT   = 1052,
    IDC_GREP_LIST   = 1053,
    IDC_GREP_REGEX  = 1054,
    IDC_GREP_MIGEMO = 1055,

    /* howm Reminder window controls */
    IDC_HOWM_LIST      = 1060,
    IDC_HOWM_DONE_CHK  = 1061,
    IDC_HOWM_MARK_DONE = 1062,
    IDC_HOWM_REFRESH   = 1063,
    IDC_HOWM_STAT      = 1064,

    /* Kami Pad (desktop sticky-stack) window controls */
    IDC_PAD_PREV = 1070,
    IDC_PAD_NEXT = 1071,
    IDC_PAD_NEW  = 1072,
    IDC_PAD_DROP = 1073,
    IDC_PAD_TOP  = 1074,
    IDC_PAD_STAT = 1075,
    IDC_PAD_EDIT = 1076,

    /* WYSIWYG formatting toolbar buttons */
    IDC_FMT_MODE   = 1029,
    IDC_FMT_H1     = 1030,
    IDC_FMT_H2     = 1031,
    IDC_FMT_BOLD   = 1032,
    IDC_FMT_ITALIC = 1033,
    IDC_FMT_STRIKE = 1034,
    IDC_FMT_UNDER  = 1035,
    IDC_FMT_BULLET = 1036,
    IDC_FMT_TODO   = 1037,
    IDC_FMT_QUOTE  = 1038,
    IDC_FMT_CODE   = 1039,
    IDC_FMT_LINK   = 1040,
    IDC_FMT_TAG    = 1041,
    IDC_FMT_IMG    = 1042,
    IDC_FMT_INFILE = 1043
};

#define FMT_BTN_COUNT 15

enum {
    IDM_NEW_PAGE    = 2000,
    IDM_IMPORT_JSON = 2001,
    IDM_EXPORT_JSON = 2002,
    IDM_EXPORT_HTML = 2006,
    IDM_IMPORT_TEXT = 2007,
    IDM_IMPORT_OBSIDIAN = 2042,
    IDM_INSERT_TEXT = 2016,
    IDM_EDIT_GREP   = 2043,
    IDM_PROJ_NEW    = 2044,
    IDM_PROJ_ADD    = 2045,
    IDM_PROJ_REMOVE = 2046,
    IDM_DB_RESTORE_REV = 2047,
    IDM_DB_RESTORE_ALL = 2048,
    IDM_DB_BACKUP   = 2049,
    IDM_CONV_TO_MD  = 2050,
    IDM_CONV_TO_CS  = 2051,
    IDM_OPEN_EXT_ED = 2017,
    IDM_SET_EXT_ED  = 2018,
    IDM_CLR_EXT_ED  = 2019,
    IDM_OPEN_FILER  = 2052,
    IDM_SET_EXT_FILER = 2053,
    IDM_CLR_EXT_FILER = 2054,
    IDM_VIEW_HOWM   = 2055,
    IDM_INSERT_HOWM = 2056,
    IDM_VIEW_TREE   = 2057,
    IDM_SET_SUSIE_DIR = 2058,
    IDM_CLR_SUSIE_DIR = 2059,
    IDM_SET_DLL_DIR   = 2060,
    IDM_CLR_DLL_DIR   = 2061,
    IDM_EXT_STATUS    = 2062,
    IDM_CLIP_SCRAP    = 2063,
    IDM_CLIP_WATCH    = 2064,
    IDM_VIEW_PAD      = 2065,
    IDM_TRAY_MIN      = 2066,
    IDM_TRAY_SHOW     = 2067,
    IDM_TRAY_EXIT     = 2068,
    IDM_CTX_RESTORE   = 2069,
    IDM_EXT_MD      = 2008,
    IDM_EXT_SB      = 2009,
    IDM_EXT_TXT     = 2014,
    IDM_OPEN_FOLDER = 2003,
    IDM_DELETE_PAGE = 2004,
    IDM_RELOAD      = 2005,
    IDM_EXIT        = 2015,
    IDM_EDIT_UNDO   = 2020,
    IDM_EDIT_CUT    = 2021,
    IDM_EDIT_COPY   = 2022,
    IDM_EDIT_PASTE  = 2023,
    IDM_EDIT_INDENT = 2024,
    IDM_EDIT_UNIND  = 2025,
    IDM_EDIT_JUMP   = 2026,
    IDM_INSERT_IMG  = 2027,
    IDM_VIEW_HOME   = 2030,
    IDM_VIEW_BACK   = 2031,
    IDM_VIEW_FWD    = 2032,
    IDM_VIEW_SPLIT  = 2033,
    IDM_VIEW_EDIT   = 2034,
    IDM_VIEW_READ   = 2035,
    IDM_VIEW_PIN    = 2036,
    IDM_VIEW_DARK   = 2037,
    IDM_HELP_KEYS   = 2040,
    IDM_CTX_OPEN    = 2010,
    IDM_CTX_EXT_ED  = 2041,
    IDM_CTX_PIN     = 2011,
    IDM_CTX_DELETE  = 2012,
    IDM_CTX_EXPLORE = 2013
};

enum {
    VIEW_EDIT  = 0,  /* 1-pane WYSIWYG (default) */
    VIEW_READ  = 1,  /* Read-only rendered view */
    VIEW_SPLIT = 2   /* 2-pane split (editor + preview) */
};

#define MAX_PROJECTS  64
#define MAX_GREP_HITS 2000
#define MAX_HOWM_ITEMS 1000

typedef struct ProjectEntry {
    wchar_t name[64];
    wchar_t dir[MAX_PATH * 2];
} ProjectEntry;

typedef struct App {
    HWND        hwnd;
    HWND        h_proj, h_tree_btn, h_home, h_back, h_fwd, h_srch, h_sort, h_new, h_img, h_grep, h_filer, h_howm, h_clip_btn, h_pad_btn, h_view, h_pin, h_theme, h_status;
    HWND        h_tt;
    HWND        h_tree;
    HWND        h_fmt[FMT_BTN_COUNT];
    HWND        h_editor;
    HWND        h_ac_list;
    HWND        h_grep_wnd;
    HWND        h_grep_edit;
    HWND        h_grep_case;
    HWND        h_grep_regex;
    HWND        h_grep_migemo;
    HWND        h_grep_stat;
    HWND        h_grep_list;
    WNDPROC     orig_grep_edit_proc;
    CsGrepHit  *grep_hits;
    int         grep_hit_cnt;
    HWND        h_howm_wnd;
    HWND        h_howm_list;
    HWND        h_howm_chk;
    HWND        h_howm_btn_done;
    HWND        h_howm_btn_ref;
    HWND        h_howm_stat;
    CsReminder *howm_items;
    int         howm_cnt;
    HMENU       h_menubar;
    HMODULE     h_riched_dll;
    int         is_richedit;
    int         in_style_update;
    WNDPROC     orig_editor_proc;
    WNDPROC     orig_srch_proc;
    HBRUSH      hbr_edit_bg;
    HBRUSH      hbr_bar_bg;
    HFONT       hfont_ui;
    HFONT       hfont_edit;

    CsStore     store;
    CsRenderCtx rctx;
    DbCache     db;

    ProjectEntry projects[MAX_PROJECTS];
    int          proj_cnt;
    int          cur_proj;

    int         on_home;         /* 1=Card Grid Home, 0=Page View */
    int         cur_page;        /* Active page index when on_home==0 */
    int         view_mode;       /* VIEW_SPLIT / VIEW_EDIT / VIEW_READ */
    int         sort_mode;
    int         dark_mode;
    int         fmt_syntax;      /* 0=Markdown, 1=Cosense */
    int         show_tree;       /* 1=left tree pane visible, 0=hidden */
    int         tree_w;          /* left tree pane width */
    int         in_tree_rebuild;
    int         clip_watch;      /* 1=auto-scrap clipboard on Ctrl+C in other apps */
    DWORD       last_clip_seq;
    int         tray_minimize;   /* 1=close button minimizes to tray */
    int         force_exit;
    int         tray_added;
    HWND        h_pad_wnd, h_pad_prev, h_pad_next, h_pad_new, h_pad_drop, h_pad_top, h_pad_stat, h_pad_edit;
    HBRUSH      hbr_pad_bg;
    WNDPROC     orig_pad_edit_proc;
    int         pad_topmost;
    int         pad_is_new;
    int         pad_pos;
    int        *pad_order;
    int         pad_order_cnt;
    int         dirty;
    wchar_t     ext_editor[MAX_PATH * 2];
    wchar_t     ext_filer[MAX_PATH * 2];
    wchar_t     susie_dir[MAX_PATH * 2];
    wchar_t     dll_dir[MAX_PATH * 2];
    FILETIME    cur_file_mtime;

    /* Filtered card list for Home */
    int        *query_idx;
    int         query_cnt;
    int         query_cap;
    wchar_t     query_text[256];

    /* Navigation history */
    int         hist[128];
    int         hist_cnt;
    int         hist_pos;

    /* Active page hops & live preview buffer */
    CsHopResult hops;
    wchar_t    *live_text;

    /* Layout rects & scroll offsets */
    RECT        rc_grid;
    RECT        rc_preview;
    RECT        rc_imgstrip;
    RECT        rc_hops;
    int         grid_scroll;
    int         grid_content_h;
    int         prev_scroll;
    int         prev_content_h;
    int         hops_scroll;
    int         hops_content_h;

    /* Hit test caches & hover */
    CsHitList   grid_hits;
    CsHitList   prev_hits;
    CsHitList   imgstrip_hits;
    CsHitList   hops_hits;
    int         grid_hover_page;
    int         hops_hover_hit;

    /* Autocomplete popup state */
    int         ac_open;
    int         ac_bracket_pos;  /* Char offset of '[' in editor */
} App;

static App g_app;

/* -------------------------------------------------------------------------
 * Security hardening & INI paths
 * ------------------------------------------------------------------------- */
static void harden_dll_search_order(void)
{
    typedef BOOL (WINAPI *PFN_SetDefaultDllDirectories)(DWORD);
    HMODULE hK32 = GetModuleHandleW(L"kernel32.dll");
    SetDllDirectoryW(L"");
    if (hK32) {
        PFN_SetDefaultDllDirectories pSetDef =
            (PFN_SetDefaultDllDirectories)(void *)GetProcAddress(hK32, "SetDefaultDllDirectories");
        if (pSetDef) {
            pSetDef(0x00000200u | 0x00000400u | 0x00000800u);
        }
    }
}

static void get_exe_dir(wchar_t *out, size_t cap)
{
    DWORD len = GetModuleFileNameW(NULL, out, (DWORD)cap);
    if (len == 0 || len >= cap) {
        wcsncpy(out, L".", cap - 1);
        out[cap - 1] = L'\0';
        return;
    }
    while (len > 0 && out[len - 1] != L'\\' && out[len - 1] != L'/') len--;
    if (len > 0) len--;
    out[len] = L'\0';
}

static void get_ini_path(wchar_t *out, size_t cap)
{
    wchar_t dir[MAX_PATH * 2];
    get_exe_dir(dir, MAX_PATH * 2);
    _snwprintf(out, cap - 1, L"%ls\\hopnote.ini", dir);
    out[cap - 1] = L'\0';
}

static void to_portable_path(const wchar_t *exe_dir, const wchar_t *full, wchar_t *out, size_t cap)
{
    size_t elen;
    if (!full || !full[0]) {
        if (cap > 0) out[0] = L'\0';
        return;
    }
    elen = wcslen(exe_dir);
    if (elen > 0 && _wcsnicmp(full, exe_dir, elen) == 0) {
        if (full[elen] == L'\0') {
            wcsncpy(out, L".", cap - 1);
            out[cap - 1] = L'\0';
            return;
        }
        if (full[elen] == L'\\' || full[elen] == L'/') {
            wcsncpy(out, full + elen + 1, cap - 1);
            out[cap - 1] = L'\0';
            return;
        }
    }
    wcsncpy(out, full, cap - 1);
    out[cap - 1] = L'\0';
}

static void from_portable_path(const wchar_t *exe_dir, const wchar_t *stored, wchar_t *out, size_t cap)
{
    if (!stored || !stored[0]) {
        if (cap > 0) out[0] = L'\0';
        return;
    }
    if ((stored[0] && stored[1] == L':') || (stored[0] == L'\\' && stored[1] == L'\\')) {
        wcsncpy(out, stored, cap - 1);
        out[cap - 1] = L'\0';
        return;
    }
    if (wcscmp(stored, L".") == 0) {
        wcsncpy(out, exe_dir, cap - 1);
        out[cap - 1] = L'\0';
        return;
    }
    if (stored[0] == L'.' && (stored[1] == L'\\' || stored[1] == L'/'))
        stored += 2;
    _snwprintf(out, cap - 1, L"%ls\\%ls", exe_dir, stored);
    out[cap - 1] = L'\0';
}

static void load_ini(wchar_t *notes_dir, size_t cap)
{
    wchar_t ini[MAX_PATH * 2], dir[MAX_PATH * 2], raw[MAX_PATH * 2];
    get_ini_path(ini, MAX_PATH * 2);
    get_exe_dir(dir, MAX_PATH * 2);

    g_app.dark_mode = GetPrivateProfileIntW(L"hopnote", L"DarkMode", 0, ini) ? 1 : 0;
    g_app.view_mode = (int)GetPrivateProfileIntW(L"hopnote", L"ViewMode", VIEW_EDIT, ini);
    if (g_app.view_mode < 0 || g_app.view_mode > 2) g_app.view_mode = VIEW_EDIT;
    g_app.sort_mode = (int)GetPrivateProfileIntW(L"hopnote", L"SortMode", CS_SORT_UPDATED, ini);
    if (g_app.sort_mode < 0 || g_app.sort_mode > 3) g_app.sort_mode = CS_SORT_UPDATED;
    g_app.store.default_ext = (int)GetPrivateProfileIntW(L"hopnote", L"DefaultExt", CS_EXT_MD, ini);
    if (g_app.store.default_ext < 0 || g_app.store.default_ext > 2) g_app.store.default_ext = CS_EXT_MD;
    g_app.fmt_syntax = (int)GetPrivateProfileIntW(L"hopnote", L"FmtSyntax",
                                                  (g_app.store.default_ext == CS_EXT_MD) ? 0 : 1, ini) ? 1 : 0;
    g_app.show_tree = GetPrivateProfileIntW(L"hopnote", L"ShowTree", 1, ini) ? 1 : 0;
    g_app.tree_w = (int)GetPrivateProfileIntW(L"hopnote", L"TreeWidth", 220, ini);
    if (g_app.tree_w < 140 || g_app.tree_w > 500) g_app.tree_w = 220;
    g_app.tray_minimize = GetPrivateProfileIntW(L"hopnote", L"TrayMinimize", 1, ini) ? 1 : 0;
    g_app.pad_topmost = GetPrivateProfileIntW(L"hopnote", L"PadTopmost", 1, ini) ? 1 : 0;

    raw[0] = L'\0';
    GetPrivateProfileStringW(L"hopnote", L"NotesDir", L"", raw, MAX_PATH * 2, ini);
    if (!raw[0]) {
        _snwprintf(notes_dir, cap - 1, L"%ls\\notes", dir);
        notes_dir[cap - 1] = L'\0';
    } else {
        from_portable_path(dir, raw, notes_dir, cap);
    }
    GetPrivateProfileStringW(L"hopnote", L"ExternalEditor", L"", g_app.ext_editor, MAX_PATH * 2, ini);
    GetPrivateProfileStringW(L"hopnote", L"ExternalFiler",  L"", g_app.ext_filer,  MAX_PATH * 2, ini);
    raw[0] = L'\0';
    GetPrivateProfileStringW(L"hopnote", L"SusiePluginDir", L"", raw, MAX_PATH * 2, ini);
    from_portable_path(dir, raw, g_app.susie_dir, MAX_PATH * 2);
    raw[0] = L'\0';
    GetPrivateProfileStringW(L"hopnote", L"ExtDllDir", L"", raw, MAX_PATH * 2, ini);
    from_portable_path(dir, raw, g_app.dll_dir, MAX_PATH * 2);
}

static void save_ini(void)
{
    wchar_t ini[MAX_PATH * 2], exe_dir[MAX_PATH * 2], rel[MAX_PATH * 2], num[16], key[32];
    int i;
    get_ini_path(ini, MAX_PATH * 2);
    get_exe_dir(exe_dir, MAX_PATH * 2);
    WritePrivateProfileStringW(L"hopnote", L"DarkMode", g_app.dark_mode ? L"1" : L"0", ini);
    _snwprintf(num, 15, L"%d", g_app.view_mode);
    WritePrivateProfileStringW(L"hopnote", L"ViewMode", num, ini);
    _snwprintf(num, 15, L"%d", g_app.sort_mode);
    WritePrivateProfileStringW(L"hopnote", L"SortMode", num, ini);
    _snwprintf(num, 15, L"%d", g_app.store.default_ext);
    WritePrivateProfileStringW(L"hopnote", L"DefaultExt", num, ini);
    WritePrivateProfileStringW(L"hopnote", L"FmtSyntax", g_app.fmt_syntax ? L"1" : L"0", ini);
    WritePrivateProfileStringW(L"hopnote", L"ShowTree",  g_app.show_tree  ? L"1" : L"0", ini);
    _snwprintf(num, 15, L"%d", g_app.tree_w);
    WritePrivateProfileStringW(L"hopnote", L"TreeWidth", num, ini);
    WritePrivateProfileStringW(L"hopnote", L"TrayMinimize", g_app.tray_minimize ? L"1" : L"0", ini);
    WritePrivateProfileStringW(L"hopnote", L"PadTopmost",   g_app.pad_topmost   ? L"1" : L"0", ini);
    to_portable_path(exe_dir, g_app.store.notes_dir, rel, MAX_PATH * 2);
    WritePrivateProfileStringW(L"hopnote", L"NotesDir", rel, ini);
    WritePrivateProfileStringW(L"hopnote", L"ExternalEditor", g_app.ext_editor, ini);
    WritePrivateProfileStringW(L"hopnote", L"ExternalFiler",  g_app.ext_filer,  ini);
    to_portable_path(exe_dir, g_app.susie_dir, rel, MAX_PATH * 2);
    WritePrivateProfileStringW(L"hopnote", L"SusiePluginDir", rel, ini);
    to_portable_path(exe_dir, g_app.dll_dir, rel, MAX_PATH * 2);
    WritePrivateProfileStringW(L"hopnote", L"ExtDllDir", rel, ini);
    _snwprintf(num, 15, L"%d", g_app.proj_cnt);
    WritePrivateProfileStringW(L"hopnote", L"ProjectCount", num, ini);
    for (i = 0; i < g_app.proj_cnt; i++) {
        _snwprintf(key, 31, L"Project%d", i);
        key[31] = L'\0';
        to_portable_path(exe_dir, g_app.projects[i].dir, rel, MAX_PATH * 2);
        WritePrivateProfileStringW(L"hopnote", key, rel, ini);
    }
}

static void reload_ext_plugins(void)
{
    wchar_t exe_dir[MAX_PATH * 2];
    get_exe_dir(exe_dir, MAX_PATH * 2);
    susie_init(exe_dir, g_app.susie_dir);
    ext_search_init(exe_dir, g_app.dll_dir);
    cs_render_clear_img_cache();
    if (g_app.h_grep_regex)
        EnableWindow(g_app.h_grep_regex, ext_regex_backend_name() != NULL);
    if (g_app.h_grep_migemo)
        EnableWindow(g_app.h_grep_migemo, ext_migemo_is_ready());
}

/* -------------------------------------------------------------------------
 * Forward declarations
 * ------------------------------------------------------------------------- */
static void layout_controls(void);
static void update_toolbar_labels(void);
static void refresh_query(void);
static void open_page_by_index(int idx, int push_hist);
static void open_page_by_title(const wchar_t *title, int push_hist);
static void show_home(void);
static void flush_current_page(void);
static void ac_close(void);
static void apply_wysiwyg_styles(void);
static void grep_run_search(void);
static void show_grep_window(void);
static void show_howm_window(void);
static void howm_refresh(void);
static void do_insert_howm_reminder(void);
static void refresh_tree(void);
static void show_pad_window(void);
static void pad_refresh_order(void);
static void scrap_from_clipboard(int silent);
static void restore_trash_revision(int64_t rev_id);

static void normalize_dir_path(const wchar_t *src, wchar_t *dst, size_t cap)
{
    size_t len;
    wcsncpy(dst, src ? src : L"", cap - 1);
    dst[cap - 1] = L'\0';
    len = wcslen(dst);
    while (len > 3 && (dst[len - 1] == L'\\' || dst[len - 1] == L'/'))
        dst[--len] = L'\0';
}

static int add_project_entry(const wchar_t *dir)
{
    wchar_t norm[MAX_PATH * 2];
    const wchar_t *base;
    int i;
    if (!dir || !dir[0]) return -1;
    normalize_dir_path(dir, norm, MAX_PATH * 2);
    for (i = 0; i < g_app.proj_cnt; i++) {
        if (_wcsicmp(g_app.projects[i].dir, norm) == 0)
            return i;
    }
    if (g_app.proj_cnt >= MAX_PROJECTS) return -1;
    i = g_app.proj_cnt++;
    wcsncpy(g_app.projects[i].dir, norm, MAX_PATH * 2 - 1);
    g_app.projects[i].dir[MAX_PATH * 2 - 1] = L'\0';
    base = wcsrchr(norm, L'\\');
    if (!base) base = wcsrchr(norm, L'/');
    base = base ? (base + 1) : norm;
    if (!base[0]) base = norm;
    wcsncpy(g_app.projects[i].name, base, 63);
    g_app.projects[i].name[63] = L'\0';
    return i;
}

static void refresh_project_combo(void)
{
    int i, cur = 0;
    wchar_t cur_norm[MAX_PATH * 2];
    normalize_dir_path(g_app.store.notes_dir, cur_norm, MAX_PATH * 2);
    if (g_app.h_proj) {
        SendMessageW(g_app.h_proj, CB_RESETCONTENT, 0, 0);
        for (i = 0; i < g_app.proj_cnt; i++) {
            SendMessageW(g_app.h_proj, CB_ADDSTRING, 0, (LPARAM)g_app.projects[i].name);
            if (_wcsicmp(g_app.projects[i].dir, cur_norm) == 0) cur = i;
        }
        g_app.cur_proj = cur;
        SendMessageW(g_app.h_proj, CB_SETCURSEL, (WPARAM)cur, 0);
    } else {
        for (i = 0; i < g_app.proj_cnt; i++) {
            if (_wcsicmp(g_app.projects[i].dir, cur_norm) == 0) cur = i;
        }
        g_app.cur_proj = cur;
    }
}

static void init_projects_list(void)
{
    wchar_t exe_dir[MAX_PATH * 2], def_dir[MAX_PATH * 2], proj_root[MAX_PATH * 2], pat[MAX_PATH * 2];
    wchar_t ini[MAX_PATH * 2], key[32], pdir[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE hf;
    int i, cnt;

    g_app.proj_cnt = 0;
    get_exe_dir(exe_dir, MAX_PATH * 2);
    _snwprintf(def_dir, MAX_PATH * 2 - 1, L"%ls\\notes", exe_dir);
    def_dir[MAX_PATH * 2 - 1] = L'\0';
    add_project_entry(def_dir);

    /* Auto-discover subfolders under <exe_dir>\projects\ */
    _snwprintf(proj_root, MAX_PATH * 2 - 1, L"%ls\\projects", exe_dir);
    proj_root[MAX_PATH * 2 - 1] = L'\0';
    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*", proj_root);
    pat[MAX_PATH * 2 - 1] = L'\0';
    hf = FindFirstFileW(pat, &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fd.cFileName[0] != L'.') {
                _snwprintf(pdir, MAX_PATH * 2 - 1, L"%ls\\%ls", proj_root, fd.cFileName);
                pdir[MAX_PATH * 2 - 1] = L'\0';
                add_project_entry(pdir);
            }
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }

    /* Load saved custom project folders from INI */
    get_ini_path(ini, MAX_PATH * 2);
    cnt = (int)GetPrivateProfileIntW(L"hopnote", L"ProjectCount", 0, ini);
    if (cnt > MAX_PROJECTS) cnt = MAX_PROJECTS;
    for (i = 0; i < cnt; i++) {
        _snwprintf(key, 31, L"Project%d", i);
        key[31] = L'\0';
        pdir[0] = L'\0';
        GetPrivateProfileStringW(L"hopnote", key, L"", pdir, MAX_PATH * 2, ini);
        if (pdir[0]) {
            wchar_t resolved[MAX_PATH * 2];
            DWORD attr;
            from_portable_path(exe_dir, pdir, resolved, MAX_PATH * 2);
            attr = GetFileAttributesW(resolved);
            if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
                add_project_entry(resolved);
        }
    }

    add_project_entry(g_app.store.notes_dir);
    refresh_project_combo();
}

static void switch_project(const wchar_t *dir)
{
    wchar_t norm[MAX_PATH * 2];
    int def_ext;
    if (!dir || !dir[0]) return;
    normalize_dir_path(dir, norm, MAX_PATH * 2);
    if (_wcsicmp(norm, g_app.store.notes_dir) == 0) return;

    flush_current_page();
    db_cache_close(&g_app.db);
    def_ext = g_app.store.default_ext;
    cs_store_free(&g_app.store);
    cs_store_init(&g_app.store, norm);
    g_app.store.default_ext = def_ext;
    cs_store_reload(&g_app.store);
    if (db_cache_open(&g_app.db, g_app.store.notes_dir))
        db_cache_sync_store(&g_app.db, &g_app.store);

    g_app.hist_cnt = 0;
    g_app.hist_pos = -1;
    g_app.cur_page = -1;
    g_app.dirty = 0;
    add_project_entry(norm);
    refresh_project_combo();
    save_ini();
    show_home();
    if (g_app.h_grep_wnd && IsWindowVisible(g_app.h_grep_wnd))
        grep_run_search();
    if (g_app.h_howm_wnd && IsWindowVisible(g_app.h_howm_wnd))
        howm_refresh();
    refresh_tree();
}

typedef struct PromptState {
    wchar_t *out;
    size_t   cap;
    int      ok;
    HWND     h_edit;
} PromptState;

static LRESULT CALLBACK prompt_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PromptState *ps = (PromptState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK && ps) {
            GetWindowTextW(ps->h_edit, ps->out, (int)ps->cap);
            ps->ok = 1;
            DestroyWindow(hwnd);
            return 0;
        }
        if (LOWORD(wParam) == IDCANCEL) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static int prompt_text_dialog(HWND owner, const wchar_t *title, const wchar_t *label, wchar_t *out, size_t cap)
{
    static int cls_reg = 0;
    HINSTANCE hi = GetModuleHandleW(NULL);
    PromptState ps;
    RECT rc;
    HWND hDlg, hLbl, hEdit, hOk, hCancel;
    MSG msg;
    int wx = 200, wy = 200;

    if (!cls_reg) {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = prompt_wnd_proc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"HopNotePromptClass";
        RegisterClassExW(&wc);
        cls_reg = 1;
    }

    if (owner && GetWindowRect(owner, &rc)) {
        wx = rc.left + (rc.right - rc.left - 360) / 2;
        wy = rc.top + (rc.bottom - rc.top - 135) / 2;
    }

    ps.out = out;
    ps.cap = cap;
    ps.ok = 0;
    ps.h_edit = NULL;
    out[0] = L'\0';

    hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"HopNotePromptClass", title,
                           WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           wx, wy, 360, 135, owner, NULL, hi, NULL);
    if (!hDlg) return 0;
    SetWindowLongPtrW(hDlg, GWLP_USERDATA, (LONG_PTR)&ps);

    hLbl    = CreateWindowW(L"STATIC", label, WS_CHILD | WS_VISIBLE, 14, 12, 326, 20, hDlg, NULL, hi, NULL);
    hEdit   = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 14, 34, 326, 24, hDlg, (HMENU)101, hi, NULL);
    hOk     = CreateWindowW(L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 174, 68, 78, 26, hDlg, (HMENU)IDOK, hi, NULL);
    hCancel = CreateWindowW(L"BUTTON", L"\u30AD\u30E3\u30F3\u30BB\u30EB", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 260, 68, 80, 26, hDlg, (HMENU)IDCANCEL, hi, NULL);
    ps.h_edit = hEdit;

    SendMessageW(hLbl,    WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hEdit,   WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hOk,     WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hCancel, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);

    if (owner) EnableWindow(owner, FALSE);
    SetFocus(hEdit);

    while (IsWindow(hDlg) && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN) {
            SendMessageW(hDlg, WM_COMMAND, IDOK, 0);
            continue;
        }
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            SendMessageW(hDlg, WM_COMMAND, IDCANCEL, 0);
            continue;
        }
        if (!IsDialogMessageW(hDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (owner) {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
    }
    return ps.ok;
}

static void do_create_new_project(void)
{
    wchar_t name[64], clean[64], exe_dir[MAX_PATH * 2], proj_root[MAX_PATH * 2], new_dir[MAX_PATH * 2];
    size_t i, o = 0;
    if (!prompt_text_dialog(g_app.hwnd,
                            L"\u65B0\u898F\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u4F5C\u6210",
                            L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u540D (projects/ \u5185\u306B\u30D5\u30A9\u30EB\u30C0\u4F5C\u6210):",
                            name, 64))
        return;
    for (i = 0; name[i] && o + 1 < 64; i++) {
        wchar_t c = name[i];
        if (c < 0x20 || c == L'\\' || c == L'/' || c == L':' || c == L'*' ||
            c == L'?' || c == L'"' || c == L'<' || c == L'>' || c == L'|')
            continue;
        clean[o++] = c;
    }
    while (o > 0 && (clean[o - 1] == L' ' || clean[o - 1] == L'.')) o--;
    clean[o] = L'\0';
    if (!clean[0]) return;

    get_exe_dir(exe_dir, MAX_PATH * 2);
    _snwprintf(proj_root, MAX_PATH * 2 - 1, L"%ls\\projects", exe_dir);
    proj_root[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(proj_root, NULL);
    _snwprintf(new_dir, MAX_PATH * 2 - 1, L"%ls\\%ls", proj_root, clean);
    new_dir[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(new_dir, NULL);
    switch_project(new_dir);
}

static void do_add_project_folder(void)
{
    BROWSEINFOW bi;
    PIDLIST_ABSOLUTE pidl;
    wchar_t dir[MAX_PATH * 2];
    memset(&bi, 0, sizeof(bi));
    bi.hwndOwner = g_app.hwnd;
    bi.lpszTitle = L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3068\u3057\u3066\u8FFD\u52A0\u3059\u308B\u30D5\u30A9\u30EB\u30C0\u3092\u9078\u629E";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return;
    if (SHGetPathFromIDListW(pidl, dir)) {
        CoTaskMemFree(pidl);
        switch_project(dir);
    } else {
        CoTaskMemFree(pidl);
    }
}

static void do_remove_current_project(void)
{
    int idx = g_app.cur_proj;
    if (idx <= 0 || idx >= g_app.proj_cnt) {
        MessageBoxW(g_app.hwnd,
                    L"\u30C7\u30D5\u30A9\u30EB\u30C8\u306E notes \u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u306F\u30EA\u30B9\u30C8\u304B\u3089\u5916\u305B\u307E\u305B\u3093\u3002",
                    APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (MessageBoxW(g_app.hwnd,
                    L"\u73FE\u5728\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u5207\u66FF\u30EA\u30B9\u30C8\u304B\u3089\u5916\u3057\u307E\u3059\u304B\uFF1F\n\uFF08\u30D5\u30A9\u30EB\u30C0\u3084\u30E1\u30E2\u30D5\u30A1\u30A4\u30EB\u306F\u524A\u9664\u3055\u308C\u307E\u305B\u3093\uFF09",
                    APP_TITLE, MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    if (idx + 1 < g_app.proj_cnt)
        memmove(&g_app.projects[idx], &g_app.projects[idx + 1],
                (size_t)(g_app.proj_cnt - idx - 1) * sizeof(ProjectEntry));
    g_app.proj_cnt--;
    switch_project(g_app.projects[0].dir);
}

/* -------------------------------------------------------------------------
 * Ultra-fast In-Memory Grep Window (modeless, incremental, jump-to-line)
 * ------------------------------------------------------------------------- */
static void grep_jump_index(int hit_idx)
{
    const CsGrepHit *h;
    size_t pos;
    if (!g_app.grep_hits || hit_idx < 0 || hit_idx >= g_app.grep_hit_cnt) return;
    h = &g_app.grep_hits[hit_idx];
    if (h->page_idx < 0 || h->page_idx >= g_app.store.count) return;

    open_page_by_index(h->page_idx, 1);
    if (g_app.view_mode == VIEW_READ) {
        g_app.view_mode = VIEW_EDIT;
        layout_controls();
        update_toolbar_labels();
    }

    pos = h->char_offset;
    if (g_app.is_richedit && g_app.store.pages[h->page_idx].body) {
        /* RichEdit counts CRLF as 1 char (\r), so subtract \n count before offset */
        const wchar_t *b = g_app.store.pages[h->page_idx].body;
        size_t i, nl = 0;
        for (i = 0; i < h->char_offset && b[i]; i++) {
            if (b[i] == L'\n') nl++;
        }
        if (pos >= nl) pos -= nl;
    }

    SetForegroundWindow(g_app.hwnd);
    SetFocus(g_app.h_editor);
    SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)pos, (LPARAM)(pos + h->match_len));
    SendMessageW(g_app.h_editor, EM_SCROLLCARET, 0, 0);
}

static void grep_run_search(void)
{
    wchar_t q[256], stat[128], lnum[16];
    int cs, use_rx = 0, use_mig = 0, total = 0, used_fts5 = 0, i;
    LARGE_INTEGER f, t0, t1;
    double ms;
    const wchar_t *mode_lbl = L"";

    if (!g_app.h_grep_wnd || !IsWindow(g_app.h_grep_wnd)) return;
    if (!g_app.grep_hits) {
        g_app.grep_hits = (CsGrepHit *)malloc(MAX_GREP_HITS * sizeof(CsGrepHit));
        if (!g_app.grep_hits) return;
    }

    GetWindowTextW(g_app.h_grep_edit, q, 256);
    cs = (SendMessageW(g_app.h_grep_case, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    if (g_app.h_grep_regex && ext_regex_backend_name())
        use_rx = (SendMessageW(g_app.h_grep_regex, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    if (g_app.h_grep_migemo && ext_migemo_is_ready())
        use_mig = (SendMessageW(g_app.h_grep_migemo, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;

    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t0);
    if (q[0] && (use_rx || use_mig)) {
        g_app.grep_hit_cnt = ext_grep_store(&g_app.store, q, cs, use_rx, use_mig,
                                            g_app.grep_hits, MAX_GREP_HITS, &total);
        mode_lbl = use_mig ? L" Migemo" : (ext_regex_backend_name() ? ext_regex_backend_name() : L" Regex");
    } else {
        g_app.grep_hit_cnt = db_cache_grep(&g_app.db, &g_app.store, q, cs,
                                           g_app.grep_hits, MAX_GREP_HITS, &total, &used_fts5);
        mode_lbl = used_fts5 ? L" FTS5" : L"";
    }
    QueryPerformanceCounter(&t1);
    ms = (f.QuadPart > 0) ? ((double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart) : 0.0;

    SendMessageW(g_app.h_grep_list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_app.h_grep_list);
    for (i = 0; i < g_app.grep_hit_cnt; i++) {
        const CsGrepHit *h = &g_app.grep_hits[i];
        LVITEMW lvi;
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        lvi.pszText = g_app.store.pages[h->page_idx].title;
        ListView_InsertItem(g_app.h_grep_list, &lvi);
        _snwprintf(lnum, 15, L"%d", h->line_no);
        lnum[15] = L'\0';
        ListView_SetItemText(g_app.h_grep_list, i, 1, lnum);
        ListView_SetItemText(g_app.h_grep_list, i, 2, (LPWSTR)h->line_text);
    }
    if (g_app.grep_hit_cnt > 0) {
        ListView_SetItemState(g_app.h_grep_list, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    SendMessageW(g_app.h_grep_list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_app.h_grep_list, NULL, FALSE);

    if (!q[0]) {
        _snwprintf(stat, 127, L"%d \u30DA\u30FC\u30B8%ls",
                   g_app.store.count, g_app.db.fts5_ready ? L" (FTS5)" : L"");
    } else if (total > g_app.grep_hit_cnt) {
        _snwprintf(stat, 127, L"%d/%d \u4EF6 (%.2f ms%ls)",
                   g_app.grep_hit_cnt, total, ms, mode_lbl);
    } else {
        _snwprintf(stat, 127, L"%d \u4EF6 (%.2f ms%ls)",
                   total, ms, mode_lbl);
    }
    stat[127] = L'\0';
    SetWindowTextW(g_app.h_grep_stat, stat);
}

/* -------------------------------------------------------------------------
 * SQLite DB Revision Restore & Full Backup/Restore UI
 * ------------------------------------------------------------------------- */
typedef struct RevDlgState {
    DbRevItem *items;
    int        count;
    int64_t    chosen_id;
    HWND       h_list;
} RevDlgState;

static LRESULT CALLBACK rev_dlg_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RevDlgState *st = (RevDlgState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK && st) {
            int sel = ListView_GetNextItem(st->h_list, -1, LVNI_SELECTED);
            if (sel >= 0 && sel < st->count) {
                st->chosen_id = st->items[sel].id;
                DestroyWindow(hwnd);
            }
            return 0;
        }
        if (LOWORD(wParam) == IDCANCEL) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_NOTIFY: {
        NMHDR *nm = (NMHDR *)lParam;
        if (st && nm && nm->idFrom == 201 && (nm->code == NM_DBLCLK || nm->code == NM_RETURN)) {
            int sel = ListView_GetNextItem(st->h_list, -1, LVNI_SELECTED);
            if (sel >= 0 && sel < st->count) {
                st->chosen_id = st->items[sel].id;
                DestroyWindow(hwnd);
            }
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void do_db_restore_revision(void)
{
    static int cls_reg = 0;
    HINSTANCE hi = GetModuleHandleW(NULL);
    DbRevItem *items;
    RevDlgState st;
    HWND hDlg, hList, hOk, hCancel;
    LVCOLUMNW col;
    RECT rc;
    MSG msg;
    int wx = 180, wy = 140, i;

    if (!g_app.db.handle) {
        MessageBoxW(g_app.hwnd, L"SQLite DB \u304C\u958B\u304B\u308C\u3066\u3044\u307E\u305B\u3093\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        return;
    }
    items = (DbRevItem *)malloc(200 * sizeof(DbRevItem));
    if (!items) return;
    memset(&st, 0, sizeof(st));
    st.items = items;
    st.count = db_cache_list_revisions(&g_app.db, NULL, items, 200);
    st.chosen_id = 0;

    if (st.count == 0) {
        free(items);
        MessageBoxW(g_app.hwnd,
                    L"\u5C65\u6B74\u30FB\u524A\u9664\u6E08\u307F\u306E\u30D0\u30C3\u30AF\u30A2\u30C3\u30D7\u306F\u307E\u3060\u3042\u308A\u307E\u305B\u3093\u3002\n\u30DA\u30FC\u30B8\u3092\u7DE8\u96C6\u30FB\u524A\u9664\u3059\u308B\u3068\u81EA\u52D5\u7684\u306B DB \u3078\u8A18\u9332\u3055\u308C\u307E\u3059\u3002",
                    APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }

    if (!cls_reg) {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = rev_dlg_proc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"HopNoteRevDlgClass";
        RegisterClassExW(&wc);
        cls_reg = 1;
    }
    if (GetWindowRect(g_app.hwnd, &rc)) {
        wx = rc.left + 80;
        wy = rc.top + 80;
    }

    hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"HopNoteRevDlgClass",
                           L"\u5C65\u6B74\u30FB\u524A\u9664\u6E08\u307F\u30DA\u30FC\u30B8\u304B\u3089\u5FA9\u5143 (SQLite DB)",
                           WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           wx, wy, 720, 420, g_app.hwnd, NULL, hi, NULL);
    if (!hDlg) { free(items); return; }
    SetWindowLongPtrW(hDlg, GWLP_USERDATA, (LONG_PTR)&st);

    hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                            10, 10, 690, 330, hDlg, (HMENU)201, hi, NULL);
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    st.h_list = hList;

    memset(&col, 0, sizeof(col));
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.cx = 128; col.pszText = L"\u4FDD\u5B58\u65E5\u6642";
    ListView_InsertColumn(hList, 0, &col);
    col.cx = 64;  col.pszText = L"\u7A2E\u5225";
    ListView_InsertColumn(hList, 1, &col);
    col.cx = 180; col.pszText = L"\u30DA\u30FC\u30B8";
    ListView_InsertColumn(hList, 2, &col);
    col.cx = 290; col.pszText = L"\u5185\u5BB9\u629C\u7C8B";
    ListView_InsertColumn(hList, 3, &col);

    for (i = 0; i < st.count; i++) {
        LVITEMW lvi;
        wchar_t tbuf[32];
        time_t tt = (time_t)items[i].saved_at;
        struct tm *lt = localtime(&tt);
        const wchar_t *rlbl = (_wcsicmp(items[i].reason, L"delete") == 0) ? L"\u524A\u9664\u524D" : L"\u7DE8\u96C6\u524D";
        if (lt) _snwprintf(tbuf, 31, L"%04d-%02d-%02d %02d:%02d",
                           lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday, lt->tm_hour, lt->tm_min);
        else wcscpy(tbuf, L"-");
        tbuf[31] = L'\0';
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        lvi.pszText = tbuf;
        ListView_InsertItem(hList, &lvi);
        ListView_SetItemText(hList, i, 1, (LPWSTR)rlbl);
        ListView_SetItemText(hList, i, 2, items[i].title);
        ListView_SetItemText(hList, i, 3, items[i].snippet);
    }
    ListView_SetItemState(hList, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);

    hOk     = CreateWindowW(L"BUTTON", L"\u9078\u629E\u3057\u305F\u7248\u3092\u5FA9\u5143", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 476, 350, 134, 28, hDlg, (HMENU)IDOK, hi, NULL);
    hCancel = CreateWindowW(L"BUTTON", L"\u9589\u3058\u308B", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 620, 350, 80, 28, hDlg, (HMENU)IDCANCEL, hi, NULL);
    SendMessageW(hList,   WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hOk,     WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hCancel, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);

    EnableWindow(g_app.hwnd, FALSE);
    SetFocus(hList);
    while (IsWindow(hDlg) && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            SendMessageW(hDlg, WM_COMMAND, IDCANCEL, 0);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    EnableWindow(g_app.hwnd, TRUE);
    SetForegroundWindow(g_app.hwnd);

    if (st.chosen_id > 0) {
        wchar_t rtitle[CS_MAX_TITLE];
        wchar_t *body = db_cache_load_revision_body(&g_app.db, st.chosen_id, rtitle, CS_MAX_TITLE);
        if (body) {
            int idx;
            flush_current_page();
            idx = cs_store_create_or_open(&g_app.store, rtitle[0] ? rtitle : L"Restored", L"");
            if (idx >= 0) {
                wchar_t *old_b = g_app.store.pages[idx].body ? _wcsdup(g_app.store.pages[idx].body) : NULL;
                cs_store_save_page(&g_app.store, idx, body);
                db_cache_record_save(&g_app.db, &g_app.store.pages[idx], old_b);
                free(old_b);
                open_page_by_index(idx, 1);
            }
            free(body);
        }
    }
    free(items);
}

static void do_db_restore_all(void)
{
    BROWSEINFOW bi;
    PIDLIST_ABSOLUTE pidl;
    wchar_t dir[MAX_PATH * 2];
    int inc_del, cnt;

    if (!g_app.db.handle) return;
    memset(&bi, 0, sizeof(bi));
    bi.hwndOwner = g_app.hwnd;
    bi.lpszTitle = L"DB \u304B\u3089\u5168\u30DA\u30FC\u30B8\u3092\u5FA9\u5143\u3059\u308B\u51FA\u529B\u5148\u30D5\u30A9\u30EB\u30C0\u3092\u9078\u629E";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return;
    if (!SHGetPathFromIDListW(pidl, dir)) {
        CoTaskMemFree(pidl);
        return;
    }
    CoTaskMemFree(pidl);

    inc_del = (MessageBoxW(g_app.hwnd,
                           L"\u524A\u9664\u6E08\u307F\u30DA\u30FC\u30B8\u3082\u4E00\u7DD2\u306B\u5FA9\u5143\u3057\u307E\u3059\u304B\uFF1F",
                           APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) ? 1 : 0;
    flush_current_page();
    cnt = db_cache_restore_all_to_dir(&g_app.db, dir, inc_del);
    {
        wchar_t msg[256];
        _snwprintf(msg, 255, L"DB \u304B\u3089 %d \u30DA\u30FC\u30B8\u3092\u5FA9\u5143\u3057\u307E\u3057\u305F\u3002", cnt);
        msg[255] = L'\0';
        MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
    }
}

static void do_db_backup(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"hopnote-backup.db";
    if (!g_app.db.handle) return;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"SQLite DB (*.db)\0*.db\0All Files (*.*)\0*.*\0";
    ofn.lpstrDefExt = L"db";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&ofn)) {
        flush_current_page();
        db_cache_sync_store(&g_app.db, &g_app.store);
        if (db_cache_backup_file(&g_app.db, path)) {
            MessageBoxW(g_app.hwnd, L"SQLite DB \u30D0\u30C3\u30AF\u30A2\u30C3\u30D7\u3092\u4FDD\u5B58\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(g_app.hwnd, L"DB \u30D0\u30C3\u30AF\u30A2\u30C3\u30D7\u306E\u4FDD\u5B58\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        }
    }
}

static LRESULT CALLBACK grep_edit_sub_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_KEYDOWN) {
        if (wParam == VK_DOWN && g_app.grep_hit_cnt > 0) {
            SetFocus(g_app.h_grep_list);
            return 0;
        }
        if (wParam == VK_RETURN && g_app.grep_hit_cnt > 0) {
            int sel = ListView_GetNextItem(g_app.h_grep_list, -1, LVNI_SELECTED);
            if (sel < 0) sel = 0;
            grep_jump_index(sel);
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            ShowWindow(g_app.h_grep_wnd, SW_HIDE);
            SetForegroundWindow(g_app.hwnd);
            return 0;
        }
    }
    return CallWindowProcW(g_app.orig_grep_edit_proc, hwnd, msg, wParam, lParam);
}

static void grep_layout(HWND hwnd)
{
    RECT rc;
    int cw, ch, lw, ew;
    GetClientRect(hwnd, &rc);
    cw = rc.right - rc.left;
    ch = rc.bottom - rc.top;
    ew = cw - 456;
    if (ew < 120) ew = 120;
    MoveWindow(g_app.h_grep_edit,   8, 8, ew, 24, TRUE);
    MoveWindow(g_app.h_grep_case,   ew + 16, 10, 106, 20, TRUE);
    MoveWindow(g_app.h_grep_regex,  ew + 124, 10, 72, 20, TRUE);
    MoveWindow(g_app.h_grep_migemo, ew + 198, 10, 68, 20, TRUE);
    MoveWindow(g_app.h_grep_stat,   cw - 178 > ew + 268 ? cw - 178 : ew + 268, 11, 170, 18, TRUE);
    MoveWindow(g_app.h_grep_list,   8, 38, cw - 16, ch - 46, TRUE);
    lw = cw - 16 - 170 - 52 - 24;
    if (lw < 160) lw = 160;
    ListView_SetColumnWidth(g_app.h_grep_list, 2, lw);
}

static LRESULT CALLBACK grep_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SIZE:
        grep_layout(hwnd);
        return 0;
    case WM_COMMAND:
        if ((LOWORD(wParam) == IDC_GREP_EDIT && HIWORD(wParam) == EN_CHANGE) ||
            LOWORD(wParam) == IDC_GREP_CASE ||
            LOWORD(wParam) == IDC_GREP_REGEX ||
            LOWORD(wParam) == IDC_GREP_MIGEMO) {
            grep_run_search();
            return 0;
        }
        break;
    case WM_NOTIFY: {
        NMHDR *nm = (NMHDR *)lParam;
        if (nm && nm->idFrom == IDC_GREP_LIST) {
            if (nm->code == NM_DBLCLK || nm->code == NM_RETURN) {
                int sel = ListView_GetNextItem(g_app.h_grep_list, -1, LVNI_SELECTED);
                if (sel >= 0) grep_jump_index(sel);
                return 0;
            }
            if (nm->code == LVN_KEYDOWN) {
                NMLVKEYDOWN *kd = (NMLVKEYDOWN *)lParam;
                if (kd->wVKey == VK_ESCAPE) {
                    ShowWindow(hwnd, SW_HIDE);
                    SetForegroundWindow(g_app.hwnd);
                    return 0;
                }
                if (kd->wVKey == VK_RETURN) {
                    int sel = ListView_GetNextItem(g_app.h_grep_list, -1, LVNI_SELECTED);
                    if (sel >= 0) grep_jump_index(sel);
                    return 0;
                }
            }
        }
        break;
    }
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void show_grep_window(void)
{
    static int cls_reg = 0;
    HINSTANCE hi = GetModuleHandleW(NULL);

    flush_current_page();

    if (!cls_reg) {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = grep_wnd_proc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"HopNoteGrepClass";
        RegisterClassExW(&wc);
        cls_reg = 1;
    }

    if (!g_app.h_grep_wnd || !IsWindow(g_app.h_grep_wnd)) {
        RECT rc;
        LVCOLUMNW col;
        int wx = 160, wy = 140;
        if (GetWindowRect(g_app.hwnd, &rc)) {
            wx = rc.left + 80;
            wy = rc.top + 80;
        }
        g_app.h_grep_wnd = CreateWindowExW(
            WS_EX_TOOLWINDOW, L"HopNoteGrepClass",
            L"HopNote \u5168\u6587 Grep \u691C\u7D22 (Ctrl+Shift+F)",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            wx, wy, 740, 460, g_app.hwnd, NULL, hi, NULL);
        if (!g_app.h_grep_wnd) return;

        g_app.h_grep_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                            0, 0, 0, 0, g_app.h_grep_wnd, (HMENU)IDC_GREP_EDIT, hi, NULL);
        g_app.h_grep_case = CreateWindowW(L"BUTTON", L"\u5927/\u5C0F\u6587\u5B57\u533A\u5225",
                                          WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                          0, 0, 0, 0, g_app.h_grep_wnd, (HMENU)IDC_GREP_CASE, hi, NULL);
        g_app.h_grep_regex = CreateWindowW(L"BUTTON", L"\u6B63\u898F\u8868\u73FE",
                                           WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                           0, 0, 0, 0, g_app.h_grep_wnd, (HMENU)IDC_GREP_REGEX, hi, NULL);
        g_app.h_grep_migemo = CreateWindowW(L"BUTTON", L"Migemo",
                                            WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                            0, 0, 0, 0, g_app.h_grep_wnd, (HMENU)IDC_GREP_MIGEMO, hi, NULL);
        EnableWindow(g_app.h_grep_regex,  ext_regex_backend_name() != NULL);
        EnableWindow(g_app.h_grep_migemo, ext_migemo_is_ready());
        g_app.h_grep_stat = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_RIGHT,
                                          0, 0, 0, 0, g_app.h_grep_wnd, (HMENU)IDC_GREP_STAT, hi, NULL);
        g_app.h_grep_list = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                            0, 0, 0, 0, g_app.h_grep_wnd, (HMENU)IDC_GREP_LIST, hi, NULL);
        ListView_SetExtendedListViewStyle(g_app.h_grep_list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        memset(&col, 0, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.cx = 170; col.pszText = L"\u30DA\u30FC\u30B8";
        ListView_InsertColumn(g_app.h_grep_list, 0, &col);
        col.cx = 52;  col.pszText = L"\u884C";
        ListView_InsertColumn(g_app.h_grep_list, 1, &col);
        col.cx = 460; col.pszText = L"\u4E00\u81F4\u3057\u305F\u884C";
        ListView_InsertColumn(g_app.h_grep_list, 2, &col);

        SendMessageW(g_app.h_grep_edit, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_grep_case, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_grep_regex, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_grep_migemo, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_grep_stat, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_grep_list, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);

        g_app.orig_grep_edit_proc = (WNDPROC)SetWindowLongPtrW(
            g_app.h_grep_edit, GWLP_WNDPROC, (LONG_PTR)grep_edit_sub_proc);
        grep_layout(g_app.h_grep_wnd);
    }

    ShowWindow(g_app.h_grep_wnd, SW_SHOW);
    SetForegroundWindow(g_app.h_grep_wnd);
    SetFocus(g_app.h_grep_edit);
    SendMessageW(g_app.h_grep_edit, EM_SETSEL, 0, -1);
    grep_run_search();
}

/* -------------------------------------------------------------------------
 * howm-style Floating/Sinking Reminder Window ([YYYY-MM-DD]@ / ! / + / - / ~ / .)
 * ------------------------------------------------------------------------- */
static const wchar_t *howm_kind_label(wchar_t kind)
{
    switch (kind) {
    case L'!': return L"! \u7DE0\u5207";
    case L'@': return L"@ \u4E88\u5B9A";
    case L'+': return L"+ TODO";
    case L'-': return L"- \u899A\u66F8";
    case L'~': return L"~ \u4FDD\u7559";
    case L'.': return L". \u6E08";
    default:   return L"?";
    }
}

static void howm_refresh(void)
{
    int inc_done, i;
    wchar_t dbuf[64], sbuf[96];

    if (!g_app.h_howm_wnd || !IsWindow(g_app.h_howm_wnd)) return;
    if (!g_app.howm_items) {
        g_app.howm_items = (CsReminder *)malloc(MAX_HOWM_ITEMS * sizeof(CsReminder));
        if (!g_app.howm_items) return;
    }

    inc_done = (SendMessageW(g_app.h_howm_chk, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    g_app.howm_cnt = cs_store_collect_reminders(&g_app.store, inc_done, g_app.howm_items, MAX_HOWM_ITEMS);

    SendMessageW(g_app.h_howm_list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_app.h_howm_list);
    for (i = 0; i < g_app.howm_cnt; i++) {
        const CsReminder *r = &g_app.howm_items[i];
        LVITEMW lvi;
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        lvi.pszText = (LPWSTR)howm_kind_label(r->kind);
        ListView_InsertItem(g_app.h_howm_list, &lvi);

        if (r->days_diff == 0) {
            _snwprintf(dbuf, 63, L"%04d-%02d-%02d (\u4ECA\u65E5)", r->year, r->month, r->day);
        } else if (r->days_diff > 0) {
            _snwprintf(dbuf, 63, L"%04d-%02d-%02d (\u3042\u3068%d\u65E5)", r->year, r->month, r->day, r->days_diff);
        } else {
            _snwprintf(dbuf, 63, L"%04d-%02d-%02d (%d\u65E5\u8D85\u904E)", r->year, r->month, r->day, -r->days_diff);
        }
        dbuf[63] = L'\0';
        ListView_SetItemText(g_app.h_howm_list, i, 1, dbuf);
        ListView_SetItemText(g_app.h_howm_list, i, 2, (LPWSTR)r->text);
        ListView_SetItemText(g_app.h_howm_list, i, 3, g_app.store.pages[r->page_idx].title);
    }
    if (g_app.howm_cnt > 0) {
        ListView_SetItemState(g_app.h_howm_list, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    SendMessageW(g_app.h_howm_list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_app.h_howm_list, NULL, FALSE);

    _snwprintf(sbuf, 95, L"%d \u4EF6 (howm \u6D6E\u304D\u6C88\u307F\u9806)", g_app.howm_cnt);
    sbuf[95] = L'\0';
    SetWindowTextW(g_app.h_howm_stat, sbuf);
}

static void howm_jump_selected(void)
{
    int sel;
    const CsReminder *r;
    size_t pos;

    if (!g_app.howm_items || !g_app.h_howm_list) return;
    sel = ListView_GetNextItem(g_app.h_howm_list, -1, LVNI_SELECTED);
    if (sel < 0 || sel >= g_app.howm_cnt) return;
    r = &g_app.howm_items[sel];
    if (r->page_idx < 0 || r->page_idx >= g_app.store.count) return;

    open_page_by_index(r->page_idx, 1);
    if (g_app.view_mode == VIEW_READ) {
        g_app.view_mode = VIEW_EDIT;
        layout_controls();
        update_toolbar_labels();
    }

    pos = r->char_offset;
    if (g_app.is_richedit && g_app.store.pages[r->page_idx].body) {
        const wchar_t *b = g_app.store.pages[r->page_idx].body;
        size_t i, nl = 0;
        for (i = 0; i < r->char_offset && b[i]; i++) {
            if (b[i] == L'\n') nl++;
        }
        if (pos >= nl) pos -= nl;
    }

    SetForegroundWindow(g_app.hwnd);
    SetFocus(g_app.h_editor);
    SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)pos, (LPARAM)(pos + 13));
    SendMessageW(g_app.h_editor, EM_SCROLLCARET, 0, 0);
}

static void howm_mark_selected_done(void)
{
    int sel, page_idx;
    size_t off, blen;
    wchar_t k, *old_b, *new_b;

    if (!g_app.howm_items || !g_app.h_howm_list) return;
    sel = ListView_GetNextItem(g_app.h_howm_list, -1, LVNI_SELECTED);
    if (sel < 0 || sel >= g_app.howm_cnt) return;

    page_idx = g_app.howm_items[sel].page_idx;
    off = g_app.howm_items[sel].char_offset;
    flush_current_page();

    if (page_idx < 0 || page_idx >= g_app.store.count) return;
    if (!g_app.store.pages[page_idx].body) return;
    blen = wcslen(g_app.store.pages[page_idx].body);
    if (off + 12 >= blen) return;
    if (g_app.store.pages[page_idx].body[off] != L'[' ||
        g_app.store.pages[page_idx].body[off + 11] != L']')
        return;
    k = g_app.store.pages[page_idx].body[off + 12];
    if (k == L'.') return;
    if (k != L'@' && k != L'!' && k != L'+' && k != L'-' && k != L'~') return;

    old_b = _wcsdup(g_app.store.pages[page_idx].body);
    new_b = _wcsdup(g_app.store.pages[page_idx].body);
    if (!old_b || !new_b) {
        free(old_b);
        free(new_b);
        return;
    }
    new_b[off + 12] = L'.';
    cs_store_save_page(&g_app.store, page_idx, new_b);
    db_cache_record_save(&g_app.db, &g_app.store.pages[page_idx], old_b);
    free(old_b);
    free(new_b);

    if (!g_app.on_home && g_app.cur_page == page_idx) {
        open_page_by_index(page_idx, 0);
    }
    howm_refresh();
}

static void howm_layout(HWND hwnd)
{
    RECT rc;
    int cw, ch, lw;
    GetClientRect(hwnd, &rc);
    cw = rc.right - rc.left;
    ch = rc.bottom - rc.top;
    MoveWindow(g_app.h_howm_chk,      8, 10, 128, 20, TRUE);
    MoveWindow(g_app.h_howm_btn_done, 142, 7, 118, 24, TRUE);
    MoveWindow(g_app.h_howm_btn_ref,  266, 7, 64, 24, TRUE);
    MoveWindow(g_app.h_howm_stat,     cw - 210 > 336 ? cw - 210 : 336, 11, 202, 18, TRUE);
    MoveWindow(g_app.h_howm_list,     8, 38, cw - 16, ch - 46, TRUE);
    lw = cw - 16 - 68 - 160 - 160 - 24;
    if (lw < 140) lw = 140;
    ListView_SetColumnWidth(g_app.h_howm_list, 2, lw);
}

static LRESULT CALLBACK howm_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SIZE:
        howm_layout(hwnd);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_HOWM_DONE_CHK || LOWORD(wParam) == IDC_HOWM_REFRESH) {
            flush_current_page();
            howm_refresh();
            return 0;
        }
        if (LOWORD(wParam) == IDC_HOWM_MARK_DONE) {
            howm_mark_selected_done();
            return 0;
        }
        break;
    case WM_NOTIFY: {
        NMHDR *nm = (NMHDR *)lParam;
        if (nm && nm->idFrom == IDC_HOWM_LIST) {
            if (nm->code == NM_DBLCLK || nm->code == NM_RETURN) {
                howm_jump_selected();
                return 0;
            }
            if (nm->code == LVN_KEYDOWN) {
                NMLVKEYDOWN *kd = (NMLVKEYDOWN *)lParam;
                if (kd->wVKey == VK_ESCAPE) {
                    ShowWindow(hwnd, SW_HIDE);
                    SetForegroundWindow(g_app.hwnd);
                    return 0;
                }
                if (kd->wVKey == VK_RETURN) {
                    howm_jump_selected();
                    return 0;
                }
                if (kd->wVKey == VK_SPACE) {
                    howm_mark_selected_done();
                    return 0;
                }
            }
        }
        break;
    }
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void show_howm_window(void)
{
    static int cls_reg = 0;
    HINSTANCE hi = GetModuleHandleW(NULL);

    flush_current_page();

    if (!cls_reg) {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = howm_wnd_proc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"HopNoteHowmClass";
        RegisterClassExW(&wc);
        cls_reg = 1;
    }

    if (!g_app.h_howm_wnd || !IsWindow(g_app.h_howm_wnd)) {
        RECT rc;
        LVCOLUMNW col;
        int wx = 180, wy = 140;
        if (GetWindowRect(g_app.hwnd, &rc)) {
            wx = rc.left + 90;
            wy = rc.top + 80;
        }
        g_app.h_howm_wnd = CreateWindowExW(
            WS_EX_TOOLWINDOW, L"HopNoteHowmClass",
            L"HopNote \u4E88\u5B9A\u30FBTODO (howm \u30EA\u30DE\u30A4\u30F3\u30C0) [Ctrl+Shift+T]",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            wx, wy, 780, 480, g_app.hwnd, NULL, hi, NULL);
        if (!g_app.h_howm_wnd) return;

        g_app.h_howm_chk = CreateWindowW(L"BUTTON", L"\u5B8C\u4E86\u6E08\u307F(.)\u3082\u8868\u793A",
                                         WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                         0, 0, 0, 0, g_app.h_howm_wnd, (HMENU)IDC_HOWM_DONE_CHK, hi, NULL);
        g_app.h_howm_btn_done = CreateWindowW(L"BUTTON", L"\u9078\u629E\u3092\u5B8C\u4E86(.) [Space]",
                                              WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                              0, 0, 0, 0, g_app.h_howm_wnd, (HMENU)IDC_HOWM_MARK_DONE, hi, NULL);
        g_app.h_howm_btn_ref = CreateWindowW(L"BUTTON", L"\u66F4\u65B0",
                                             WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                             0, 0, 0, 0, g_app.h_howm_wnd, (HMENU)IDC_HOWM_REFRESH, hi, NULL);
        g_app.h_howm_stat = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_RIGHT,
                                          0, 0, 0, 0, g_app.h_howm_wnd, (HMENU)IDC_HOWM_STAT, hi, NULL);
        g_app.h_howm_list = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                            0, 0, 0, 0, g_app.h_howm_wnd, (HMENU)IDC_HOWM_LIST, hi, NULL);
        ListView_SetExtendedListViewStyle(g_app.h_howm_list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        memset(&col, 0, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.cx = 68;  col.pszText = L"\u7A2E\u5225";
        ListView_InsertColumn(g_app.h_howm_list, 0, &col);
        col.cx = 160; col.pszText = L"\u65E5\u4ED8";
        ListView_InsertColumn(g_app.h_howm_list, 1, &col);
        col.cx = 360; col.pszText = L"\u5185\u5BB9";
        ListView_InsertColumn(g_app.h_howm_list, 2, &col);
        col.cx = 160; col.pszText = L"\u30DA\u30FC\u30B8";
        ListView_InsertColumn(g_app.h_howm_list, 3, &col);

        SendMessageW(g_app.h_howm_chk,      WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_howm_btn_done, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_howm_btn_ref,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_howm_stat,     WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_howm_list,     WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        howm_layout(g_app.h_howm_wnd);
    }

    howm_refresh();
    ShowWindow(g_app.h_howm_wnd, SW_SHOW);
    SetForegroundWindow(g_app.h_howm_wnd);
    SetFocus(g_app.h_howm_list);
}

static void do_insert_howm_reminder(void)
{
    SYSTEMTIME st;
    wchar_t buf[32];
    if (g_app.on_home || g_app.cur_page < 0 || g_app.cur_page >= g_app.store.count) return;
    if (g_app.view_mode == VIEW_READ) {
        g_app.view_mode = VIEW_EDIT;
        layout_controls();
        update_toolbar_labels();
    }
    GetLocalTime(&st);
    _snwprintf(buf, 31, L"[%04d-%02d-%02d]+ ", st.wYear, st.wMonth, st.wDay);
    buf[31] = L'\0';
    SetFocus(g_app.h_editor);
    SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)buf);
}

/* -------------------------------------------------------------------------
 * Mailer-style Left Tree Pane (Pinned / Hierarchy-All / Tags / Months)
 * ------------------------------------------------------------------------- */
typedef struct TreeGroup {
    wchar_t key[96];
    int    *pages;
    int     cnt;
    int     cap;
} TreeGroup;

static int cmp_tree_group_asc(const void *a, const void *b)
{
    const TreeGroup *ga = (const TreeGroup *)a;
    const TreeGroup *gb = (const TreeGroup *)b;
    return _wcsicmp(ga->key, gb->key);
}

static int cmp_tree_group_desc(const void *a, const void *b)
{
    const TreeGroup *ga = (const TreeGroup *)a;
    const TreeGroup *gb = (const TreeGroup *)b;
    return -_wcsicmp(ga->key, gb->key);
}

static void tree_group_add(TreeGroup **arr, int *cnt, int *cap, const wchar_t *key, int page_idx)
{
    int i;
    if (!key || !key[0]) return;
    for (i = 0; i < *cnt; i++) {
        if (_wcsicmp((*arr)[i].key, key) == 0) {
            TreeGroup *g = &(*arr)[i];
            int j;
            for (j = 0; j < g->cnt; j++)
                if (g->pages[j] == page_idx) return;
            if (g->cnt >= g->cap) {
                g->cap = g->cap ? g->cap * 2 : 8;
                g->pages = (int *)realloc(g->pages, (size_t)g->cap * sizeof(int));
            }
            if (g->pages) g->pages[g->cnt++] = page_idx;
            return;
        }
    }
    if (*cnt >= *cap) {
        *cap = *cap ? (*cap * 2) : 32;
        *arr = (TreeGroup *)realloc(*arr, (size_t)(*cap) * sizeof(TreeGroup));
    }
    if (!*arr) return;
    {
        TreeGroup *g = &(*arr)[(*cnt)++];
        memset(g, 0, sizeof(*g));
        wcsncpy(g->key, key, 95);
        g->key[95] = L'\0';
        g->cap = 8;
        g->pages = (int *)malloc((size_t)g->cap * sizeof(int));
        if (g->pages) g->pages[g->cnt++] = page_idx;
    }
}

static HTREEITEM tree_insert_item(HTREEITEM parent, const wchar_t *text, LPARAM lparam)
{
    TVINSERTSTRUCTW tvis;
    memset(&tvis, 0, sizeof(tvis));
    tvis.hParent = parent;
    tvis.hInsertAfter = TVI_LAST;
    tvis.item.mask = TVIF_TEXT | TVIF_PARAM;
    tvis.item.pszText = (LPWSTR)text;
    tvis.item.lParam = lparam;
    return TreeView_InsertItem(g_app.h_tree, &tvis);
}

static HTREEITEM tree_find_or_add_folder(HTREEITEM parent, const wchar_t *seg)
{
    HTREEITEM h = TreeView_GetChild(g_app.h_tree, parent);
    wchar_t buf[CS_MAX_TITLE];
    while (h) {
        TVITEMW it;
        memset(&it, 0, sizeof(it));
        it.mask = TVIF_TEXT | TVIF_PARAM;
        it.hItem = h;
        it.pszText = buf;
        it.cchTextMax = CS_MAX_TITLE;
        if (TreeView_GetItem(g_app.h_tree, &it)) {
            if (it.lParam == (LPARAM)-1 && _wcsicmp(buf, seg) == 0)
                return h;
        }
        h = TreeView_GetNextSibling(g_app.h_tree, h);
    }
    return tree_insert_item(parent, seg, (LPARAM)-1);
}

static void refresh_tree(void)
{
    int n, i, j, pin_cnt = 0;
    int *order;
    wchar_t lbl[160];
    HTREEITEM h_all;
    TreeGroup *tags = NULL; int tag_cnt = 0, tag_cap = 0;
    TreeGroup *months = NULL; int mon_cnt = 0, mon_cap = 0;

    if (!g_app.h_tree || !IsWindow(g_app.h_tree)) return;

    g_app.in_tree_rebuild = 1;
    SendMessageW(g_app.h_tree, WM_SETREDRAW, FALSE, 0);
    TreeView_DeleteAllItems(g_app.h_tree);

    n = g_app.store.count;
    order = (int *)malloc((size_t)(n > 0 ? n : 1) * sizeof(int));
    if (!order) {
        SendMessageW(g_app.h_tree, WM_SETREDRAW, TRUE, 0);
        g_app.in_tree_rebuild = 0;
        return;
    }
    n = cs_store_query(&g_app.store, L"", g_app.sort_mode, order, n > 0 ? n : 1);

    /* 1. Pinned */
    for (i = 0; i < n; i++)
        if (g_app.store.pages[order[i]].pinned) pin_cnt++;
    if (pin_cnt > 0) {
        HTREEITEM h_pin;
        _snwprintf(lbl, 159, L"\u2605 \u30D4\u30F3\u7559\u3081 (%d)", pin_cnt);
        lbl[159] = L'\0';
        h_pin = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1);
        for (i = 0; i < n; i++) {
            int pidx = order[i];
            if (g_app.store.pages[pidx].pinned)
                tree_insert_item(h_pin, g_app.store.pages[pidx].title, (LPARAM)pidx);
        }
        TreeView_Expand(g_app.h_tree, h_pin, TVE_EXPAND);
    }

    /* 2. All pages with '/' hierarchy */
    _snwprintf(lbl, 159, L"\u3059\u3079\u3066 (%d)", n);
    lbl[159] = L'\0';
    h_all = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1);
    for (i = 0; i < n; i++) {
        int pidx = order[i];
        const CsPage *p = &g_app.store.pages[pidx];
        const wchar_t *cur = p->title;
        HTREEITEM parent = h_all;
        const wchar_t *slash;
        while ((slash = wcschr(cur, L'/')) != NULL) {
            wchar_t seg[CS_MAX_TITLE];
            size_t slen = (size_t)(slash - cur);
            if (slen >= CS_MAX_TITLE) slen = CS_MAX_TITLE - 1;
            if (slen > 0) {
                memcpy(seg, cur, slen * sizeof(wchar_t));
                seg[slen] = L'\0';
                parent = tree_find_or_add_folder(parent, seg);
            }
            cur = slash + 1;
        }
        tree_insert_item(parent, cur[0] ? cur : p->title, (LPARAM)pidx);

        /* Collect tags/links & months */
        for (j = 0; j < p->link_cnt; j++) {
            if (p->links[j] && p->links[j][0])
                tree_group_add(&tags, &tag_cnt, &tag_cap, p->links[j], pidx);
        }
        {
            time_t t = (time_t)p->updated;
            struct tm *tmv = localtime(&t);
            if (tmv) {
                wchar_t ym[16];
                _snwprintf(ym, 15, L"%04d-%02d", tmv->tm_year + 1900, tmv->tm_mon + 1);
                ym[15] = L'\0';
                tree_group_add(&months, &mon_cnt, &mon_cap, ym, pidx);
            }
        }
    }
    TreeView_Expand(g_app.h_tree, h_all, TVE_EXPAND);

    /* 3. Tags */
    if (tag_cnt > 0) {
        HTREEITEM h_tags;
        qsort(tags, (size_t)tag_cnt, sizeof(TreeGroup), cmp_tree_group_asc);
        _snwprintf(lbl, 159, L"# \u30BF\u30B0\u5225 (%d)", tag_cnt);
        lbl[159] = L'\0';
        h_tags = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1);
        for (i = 0; i < tag_cnt; i++) {
            HTREEITEM ht;
            _snwprintf(lbl, 159, L"#%ls (%d)", tags[i].key, tags[i].cnt);
            lbl[159] = L'\0';
            ht = tree_insert_item(h_tags, lbl, (LPARAM)-1);
            for (j = 0; j < tags[i].cnt; j++) {
                int pidx = tags[i].pages[j];
                tree_insert_item(ht, g_app.store.pages[pidx].title, (LPARAM)pidx);
            }
            free(tags[i].pages);
        }
        free(tags);
    }

    /* 4. Months */
    if (mon_cnt > 0) {
        HTREEITEM h_mons;
        qsort(months, (size_t)mon_cnt, sizeof(TreeGroup), cmp_tree_group_desc);
        _snwprintf(lbl, 159, L"\u66F4\u65B0\u6708\u5225 (%d)", mon_cnt);
        lbl[159] = L'\0';
        h_mons = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1);
        for (i = 0; i < mon_cnt; i++) {
            HTREEITEM hm;
            _snwprintf(lbl, 159, L"%ls (%d)", months[i].key, months[i].cnt);
            lbl[159] = L'\0';
            hm = tree_insert_item(h_mons, lbl, (LPARAM)-1);
            for (j = 0; j < months[i].cnt; j++) {
                int pidx = months[i].pages[j];
                tree_insert_item(hm, g_app.store.pages[pidx].title, (LPARAM)pidx);
            }
            free(months[i].pages);
        }
        free(months);
    }

    /* 5. Trash (deleted revisions from SQLite DB) */
    if (g_app.db.handle) {
        DbRevItem *revs = (DbRevItem *)malloc(64 * sizeof(DbRevItem));
        if (revs) {
            int rcnt = db_cache_list_revisions(&g_app.db, NULL, revs, 64);
            int dcnt = 0;
            for (i = 0; i < rcnt; i++) {
                if (_wcsicmp(revs[i].reason, L"delete") == 0 &&
                    cs_store_find(&g_app.store, revs[i].title) < 0)
                    dcnt++;
            }
            if (dcnt > 0) {
                HTREEITEM h_tr;
                _snwprintf(lbl, 159, L"\u30B4\u30DF\u7BB1 (%d)", dcnt);
                lbl[159] = L'\0';
                h_tr = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1);
                for (i = 0; i < rcnt; i++) {
                    if (_wcsicmp(revs[i].reason, L"delete") == 0 &&
                        cs_store_find(&g_app.store, revs[i].title) < 0) {
                        tree_insert_item(h_tr, revs[i].title, (LPARAM)(-(1000 + (INT_PTR)revs[i].id)));
                    }
                }
            }
            free(revs);
        }
    }

    free(order);
    SendMessageW(g_app.h_tree, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_app.h_tree, NULL, FALSE);
    g_app.in_tree_rebuild = 0;
}

static void restore_trash_revision(int64_t rev_id)
{
    wchar_t title[CS_MAX_TITLE];
    wchar_t *body;
    int idx;
    if (!g_app.db.handle || rev_id <= 0) return;
    title[0] = L'\0';
    body = db_cache_load_revision_body(&g_app.db, rev_id, title, CS_MAX_TITLE);
    if (!body || !title[0]) {
        free(body);
        return;
    }
    idx = cs_store_create_or_open(&g_app.store, title, body);
    if (idx >= 0) {
        cs_store_save_page(&g_app.store, idx, body);
        db_cache_record_save(&g_app.db, &g_app.store.pages[idx], NULL);
        refresh_query();
        refresh_tree();
        pad_refresh_order();
        open_page_by_index(idx, 1);
    }
    free(body);
}

/* -------------------------------------------------------------------------
 * System Tray Residency (Shell_NotifyIconW)
 * ------------------------------------------------------------------------- */
static void tray_add(HWND hwnd)
{
    NOTIFYICONDATAW nid;
    if (g_app.tray_added) return;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wcsncpy(nid.szTip, L"HopNote", 127);
    if (Shell_NotifyIconW(NIM_ADD, &nid))
        g_app.tray_added = 1;
}

static void tray_remove(HWND hwnd)
{
    NOTIFYICONDATAW nid;
    if (!g_app.tray_added) return;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = 1;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    g_app.tray_added = 0;
}

static void tray_notify_balloon(const wchar_t *title, const wchar_t *info)
{
    NOTIFYICONDATAW nid;
    if (!g_app.tray_added) return;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_app.hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_INFO;
    nid.dwInfoFlags = NIIF_INFO;
    wcsncpy(nid.szInfoTitle, title ? title : APP_TITLE, 63);
    wcsncpy(nid.szInfo, info ? info : L"", 255);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

static void tray_show_menu(HWND hwnd)
{
    HMENU hm = CreatePopupMenu();
    POINT pt;
    int cmd;
    GetCursorPos(&pt);
    AppendMenuW(hm, MF_STRING, IDM_TRAY_SHOW,  L"HopNote \u3092\u8868\u793A");
    AppendMenuW(hm, MF_STRING, IDM_VIEW_PAD,   L"\u7D19\u675F\u4ED8\u7B8B\u3092\u8868\u793A (Ctrl+Alt+S)");
    AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hm, MF_STRING, IDM_CLIP_SCRAP, L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u304B\u3089\u65B0\u898F\u30E1\u30E2 (Ctrl+Alt+V)");
    AppendMenuW(hm, MF_STRING | (g_app.clip_watch ? MF_CHECKED : 0), IDM_CLIP_WATCH,
                L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u81EA\u52D5\u76E3\u8996 (Ctrl+C \u3067\u81EA\u52D5\u53D6\u8FBC)");
    AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hm, MF_STRING, IDM_TRAY_EXIT,  L"\u7D42\u4E86");
    SetForegroundWindow(hwnd);
    cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(hm);
    if (cmd > 0) SendMessageW(hwnd, WM_COMMAND, (WPARAM)cmd, 0);
}

/* -------------------------------------------------------------------------
 * Kami2001-style Clipboard Auto-Watcher & One-Click Scrap
 * ------------------------------------------------------------------------- */
static void set_clip_watch(int enable)
{
    typedef BOOL (WINAPI *PFN_AddClip)(HWND);
    typedef BOOL (WINAPI *PFN_RemClip)(HWND);
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    g_app.clip_watch = enable ? 1 : 0;
    g_app.last_clip_seq = GetClipboardSequenceNumber();
    if (u32 && g_app.hwnd) {
        if (g_app.clip_watch) {
            PFN_AddClip fn = (PFN_AddClip)GetProcAddress(u32, "AddClipboardFormatListener");
            if (fn) fn(g_app.hwnd);
        } else {
            PFN_RemClip fn = (PFN_RemClip)GetProcAddress(u32, "RemoveClipboardFormatListener");
            if (fn) fn(g_app.hwnd);
        }
    }
    update_toolbar_labels();
}

static void scrap_from_clipboard(int silent)
{
    wchar_t src_win[160] = L"";
    wchar_t title[CS_MAX_TITLE];
    wchar_t *clip_txt = NULL;
    wchar_t *body = NULL;
    SYSTEMTIME st;
    HWND hfg = GetForegroundWindow();
    int idx;

    if (hfg && hfg != g_app.hwnd && hfg != g_app.h_pad_wnd) {
        GetWindowTextW(hfg, src_win, 159);
        src_win[159] = L'\0';
    }

    if (!OpenClipboard(g_app.hwnd)) return;
    if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        HANDLE h = GetClipboardData(CF_UNICODETEXT);
        if (h) {
            const wchar_t *p = (const wchar_t *)GlobalLock(h);
            if (p && p[0]) clip_txt = _wcsdup(p);
            if (p) GlobalUnlock(h);
        }
    }
    CloseClipboard();

    if (!clip_txt || !clip_txt[0]) {
        free(clip_txt);
        return;
    }

    GetLocalTime(&st);
    /* Derive title from first non-empty line */
    {
        const wchar_t *p = clip_txt;
        size_t o = 0;
        while (*p == L' ' || *p == L'\t' || *p == L'\r' || *p == L'\n') p++;
        while (*p && *p != L'\r' && *p != L'\n' && o < 48) {
            wchar_t c = *p++;
            if (c == L'\\' || c == L'/' || c == L':' || c == L'*' || c == L'?' ||
                c == L'"' || c == L'<' || c == L'>' || c == L'|') c = L' ';
            title[o++] = c;
        }
        while (o > 0 && title[o - 1] == L' ') o--;
        title[o] = L'\0';
        if (!title[0]) {
            _snwprintf(title, CS_MAX_TITLE - 1, L"Clip %04d-%02d-%02d %02d-%02d-%02d",
                       st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
            title[CS_MAX_TITLE - 1] = L'\0';
        } else if (cs_store_find(&g_app.store, title) >= 0) {
            size_t tlen = wcslen(title);
            _snwprintf(title + tlen, CS_MAX_TITLE - 1 - tlen, L" (%02d%02d%02d)",
                       st.wHour, st.wMinute, st.wSecond);
            title[CS_MAX_TITLE - 1] = L'\0';
        }
    }

    {
        size_t clen = wcslen(clip_txt);
        size_t bcap = clen + wcslen(title) + wcslen(src_win) + 128;
        body = (wchar_t *)malloc(bcap * sizeof(wchar_t));
        if (body) {
            if (src_win[0]) {
                _snwprintf(body, bcap - 1, L"%ls\r\n> Source: %ls (%04d-%02d-%02d %02d:%02d)\r\n\r\n%ls",
                           title, src_win, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, clip_txt);
            } else {
                _snwprintf(body, bcap - 1, L"%ls\r\n> Clipped: %04d-%02d-%02d %02d:%02d\r\n\r\n%ls",
                           title, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, clip_txt);
            }
            body[bcap - 1] = L'\0';
            idx = cs_store_create_or_open(&g_app.store, title, body);
            if (idx >= 0) {
                cs_store_save_page(&g_app.store, idx, body);
                db_cache_record_save(&g_app.db, &g_app.store.pages[idx], NULL);
                refresh_query();
                refresh_tree();
                pad_refresh_order();
                if (!silent) {
                    ShowWindow(g_app.hwnd, SW_SHOW);
                    SetForegroundWindow(g_app.hwnd);
                    open_page_by_index(idx, 1);
                } else {
                    wchar_t nmsg[256];
                    _snwprintf(nmsg, 255, L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u304B\u3089\u53D6\u308A\u8FBC\u307F\u307E\u3057\u305F: %ls", title);
                    nmsg[255] = L'\0';
                    tray_notify_balloon(L"HopNote \u30B9\u30AF\u30E9\u30C3\u30D7", nmsg);
                }
            }
            free(body);
        }
    }
    free(clip_txt);
}

/* -------------------------------------------------------------------------
 * Desktop Sticky-Stack Pad ("Kami Pad" - flip pages or jot & drop to folder)
 * ------------------------------------------------------------------------- */
static void pad_update_stat(void)
{
    wchar_t buf[96];
    if (!g_app.h_pad_stat) return;
    if (g_app.pad_is_new) {
        _snwprintf(buf, 95, L"\u65B0\u898F\u306E\u7D19 (Ctrl+Enter\u3067\u653E\u308A\u8FBC\u3080)");
    } else if (g_app.pad_order_cnt > 0 && g_app.pad_pos >= 0 && g_app.pad_pos < g_app.pad_order_cnt) {
        _snwprintf(buf, 95, L"%d / %d", g_app.pad_pos + 1, g_app.pad_order_cnt);
    } else {
        _snwprintf(buf, 95, L"0 / 0");
    }
    buf[95] = L'\0';
    SetWindowTextW(g_app.h_pad_stat, buf);
}

static void pad_load_current(void)
{
    if (!g_app.h_pad_edit) return;
    if (g_app.pad_is_new) {
        SetWindowTextW(g_app.h_pad_edit, L"");
        SetWindowTextW(g_app.h_pad_wnd, L"HopNote \u7D19\u675F\u4ED8\u7B8B - \u65B0\u898F");
    } else if (g_app.pad_order && g_app.pad_pos >= 0 && g_app.pad_pos < g_app.pad_order_cnt) {
        int pidx = g_app.pad_order[g_app.pad_pos];
        if (pidx >= 0 && pidx < g_app.store.count) {
            wchar_t wt[300];
            SetWindowTextW(g_app.h_pad_edit, g_app.store.pages[pidx].body ? g_app.store.pages[pidx].body : L"");
            _snwprintf(wt, 299, L"\u7D19\u675F - %ls", g_app.store.pages[pidx].title);
            wt[299] = L'\0';
            SetWindowTextW(g_app.h_pad_wnd, wt);
        }
    }
    pad_update_stat();
}

static void pad_refresh_order(void)
{
    int n = g_app.store.count;
    free(g_app.pad_order);
    g_app.pad_order = (int *)malloc((size_t)(n > 0 ? n : 1) * sizeof(int));
    if (!g_app.pad_order) {
        g_app.pad_order_cnt = 0;
        return;
    }
    g_app.pad_order_cnt = cs_store_query(&g_app.store, L"", CS_SORT_UPDATED, g_app.pad_order, n > 0 ? n : 1);
    if (g_app.pad_pos >= g_app.pad_order_cnt) g_app.pad_pos = g_app.pad_order_cnt > 0 ? g_app.pad_order_cnt - 1 : 0;
    if (g_app.h_pad_wnd && IsWindowVisible(g_app.h_pad_wnd) && !g_app.pad_is_new)
        pad_load_current();
}

static void pad_save_and_drop(int start_new_after)
{
    int len;
    wchar_t *txt;
    if (!g_app.h_pad_edit) return;
    len = GetWindowTextLengthW(g_app.h_pad_edit);
    if (len <= 0) return;
    txt = (wchar_t *)malloc((size_t)(len + 2) * sizeof(wchar_t));
    if (!txt) return;
    GetWindowTextW(g_app.h_pad_edit, txt, len + 1);
    txt[len] = L'\0';

    if (g_app.pad_is_new) {
        wchar_t title[CS_MAX_TITLE];
        const wchar_t *p = txt;
        size_t o = 0;
        SYSTEMTIME st;
        int idx;
        GetLocalTime(&st);
        while (*p == L' ' || *p == L'\t' || *p == L'\r' || *p == L'\n') p++;
        while (*p && *p != L'\r' && *p != L'\n' && o < 64) {
            wchar_t c = *p++;
            if (c == L'\\' || c == L'/' || c == L':' || c == L'*' || c == L'?' ||
                c == L'"' || c == L'<' || c == L'>' || c == L'|') c = L' ';
            title[o++] = c;
        }
        while (o > 0 && title[o - 1] == L' ') o--;
        title[o] = L'\0';
        if (!title[0]) {
            _snwprintf(title, CS_MAX_TITLE - 1, L"%04d-%02d-%02d %02d-%02d-%02d",
                       st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
            title[CS_MAX_TITLE - 1] = L'\0';
        }
        idx = cs_store_create_or_open(&g_app.store, title, txt);
        if (idx >= 0) {
            cs_store_save_page(&g_app.store, idx, txt);
            db_cache_record_save(&g_app.db, &g_app.store.pages[idx], NULL);
            refresh_query();
            refresh_tree();
            pad_refresh_order();
            if (start_new_after) {
                g_app.pad_is_new = 1;
                pad_load_current();
                SetWindowTextW(g_app.h_pad_stat, L"\u653E\u308A\u8FBC\u307F\u307E\u3057\u305F!");
            } else {
                g_app.pad_is_new = 0;
                g_app.pad_pos = 0;
                pad_load_current();
            }
        }
    } else if (g_app.pad_order && g_app.pad_pos >= 0 && g_app.pad_pos < g_app.pad_order_cnt) {
        int pidx = g_app.pad_order[g_app.pad_pos];
        if (pidx >= 0 && pidx < g_app.store.count) {
            wchar_t *old_b = g_app.store.pages[pidx].body ? _wcsdup(g_app.store.pages[pidx].body) : NULL;
            cs_store_save_page(&g_app.store, pidx, txt);
            db_cache_record_save(&g_app.db, &g_app.store.pages[pidx], old_b);
            free(old_b);
            if (!g_app.on_home && g_app.cur_page == pidx)
                open_page_by_index(pidx, 0);
            refresh_query();
            refresh_tree();
            SetWindowTextW(g_app.h_pad_stat, L"\u4FDD\u5B58\u3057\u307E\u3057\u305F");
        }
    }
    free(txt);
}

static LRESULT CALLBACK pad_edit_sub_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_KEYDOWN) {
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == VK_RETURN) {
            pad_save_and_drop(1);
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'S') {
            pad_save_and_drop(0);
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'N') {
            g_app.pad_is_new = 1;
            pad_load_current();
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            ShowWindow(g_app.h_pad_wnd, SW_HIDE);
            return 0;
        }
    }
    if (msg == WM_SYSKEYDOWN) {
        if (wParam == VK_LEFT)  { SendMessageW(g_app.h_pad_wnd, WM_COMMAND, IDC_PAD_PREV, 0); return 0; }
        if (wParam == VK_RIGHT) { SendMessageW(g_app.h_pad_wnd, WM_COMMAND, IDC_PAD_NEXT, 0); return 0; }
    }
    return CallWindowProcW(g_app.orig_pad_edit_proc, hwnd, msg, wParam, lParam);
}

static void pad_layout(HWND hwnd)
{
    RECT rc;
    int cw, ch;
    GetClientRect(hwnd, &rc);
    cw = rc.right - rc.left;
    ch = rc.bottom - rc.top;
    MoveWindow(g_app.h_pad_prev, 4, 4, 24, 22, TRUE);
    MoveWindow(g_app.h_pad_next, 30, 4, 24, 22, TRUE);
    MoveWindow(g_app.h_pad_new,  58, 4, 24, 22, TRUE);
    MoveWindow(g_app.h_pad_drop, 86, 4, 68, 22, TRUE);
    MoveWindow(g_app.h_pad_top,  cw - 30, 4, 26, 22, TRUE);
    MoveWindow(g_app.h_pad_stat, 158, 7, cw - 192 > 40 ? cw - 192 : 40, 18, TRUE);
    MoveWindow(g_app.h_pad_edit, 0, 30, cw, ch - 30 > 40 ? ch - 30 : 40, TRUE);
}

static LRESULT CALLBACK pad_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SIZE:
        pad_layout(hwnd);
        return 0;
    case WM_CTLCOLOREDIT:
        if ((HWND)lParam == g_app.h_pad_edit) {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, g_app.dark_mode ? RGB(238, 234, 218) : RGB(40, 36, 24));
            SetBkColor(hdc, g_app.dark_mode ? RGB(44, 42, 34) : RGB(255, 252, 232));
            return (LRESULT)g_app.hbr_pad_bg;
        }
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_PAD_PREV:
            if (g_app.pad_order_cnt > 0) {
                if (g_app.pad_is_new) { g_app.pad_is_new = 0; g_app.pad_pos = 0; }
                else if (g_app.pad_pos > 0) g_app.pad_pos--;
                pad_load_current();
            }
            return 0;
        case IDC_PAD_NEXT:
            if (g_app.pad_order_cnt > 0) {
                if (g_app.pad_is_new) { g_app.pad_is_new = 0; g_app.pad_pos = 0; }
                else if (g_app.pad_pos + 1 < g_app.pad_order_cnt) g_app.pad_pos++;
                pad_load_current();
            }
            return 0;
        case IDC_PAD_NEW:
            g_app.pad_is_new = 1;
            pad_load_current();
            SetFocus(g_app.h_pad_edit);
            return 0;
        case IDC_PAD_DROP:
            pad_save_and_drop(1);
            SetFocus(g_app.h_pad_edit);
            return 0;
        case IDC_PAD_TOP:
            g_app.pad_topmost = !g_app.pad_topmost;
            SetWindowPos(hwnd, g_app.pad_topmost ? HWND_TOPMOST : HWND_NOTOPMOST,
                         0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            SetWindowTextW(g_app.h_pad_top, g_app.pad_topmost ? L"\u2605" : L"\u2606");
            save_ini();
            return 0;
        }
        break;
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void show_pad_window(void)
{
    static int cls_reg = 0;
    HINSTANCE hi = GetModuleHandleW(NULL);

    flush_current_page();
    pad_refresh_order();

    if (!cls_reg) {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = pad_wnd_proc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"HopNotePadClass";
        RegisterClassExW(&wc);
        cls_reg = 1;
    }

    if (!g_app.h_pad_wnd || !IsWindow(g_app.h_pad_wnd)) {
        int wx = GetSystemMetrics(SM_CXSCREEN) - 390;
        int wy = 90;
        if (wx < 40) wx = 40;
        g_app.h_pad_wnd = CreateWindowExW(
            WS_EX_TOOLWINDOW | (g_app.pad_topmost ? WS_EX_TOPMOST : 0),
            L"HopNotePadClass",
            L"HopNote \u7D19\u675F\u4ED8\u7B8B",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            wx, wy, 350, 380, NULL, NULL, hi, NULL);
        if (!g_app.h_pad_wnd) return;

        g_app.h_pad_prev = CreateWindowW(L"BUTTON", L"\u25C0", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_PREV, hi, NULL);
        g_app.h_pad_next = CreateWindowW(L"BUTTON", L"\u25B6", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_NEXT, hi, NULL);
        g_app.h_pad_new  = CreateWindowW(L"BUTTON", L"+", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_NEW, hi, NULL);
        g_app.h_pad_drop = CreateWindowW(L"BUTTON", L"\u653E\u308A\u8FBC\u3080", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_DROP, hi, NULL);
        g_app.h_pad_top  = CreateWindowW(L"BUTTON", g_app.pad_topmost ? L"\u2605" : L"\u2606", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_TOP, hi, NULL);
        g_app.h_pad_stat = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_STAT, hi, NULL);
        g_app.h_pad_edit = CreateWindowExW(0, L"EDIT", L"",
                                           WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                                           0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_EDIT, hi, NULL);
        SendMessageW(g_app.h_pad_prev, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_next, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_new,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_drop, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_top,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_stat, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_edit, WM_SETFONT, (WPARAM)g_app.hfont_edit, TRUE);
        SendMessageW(g_app.h_pad_edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(8, 8));
        g_app.orig_pad_edit_proc = (WNDPROC)SetWindowLongPtrW(
            g_app.h_pad_edit, GWLP_WNDPROC, (LONG_PTR)pad_edit_sub_proc);
        g_app.pad_is_new = 1;
        pad_layout(g_app.h_pad_wnd);
    }

    pad_load_current();
    ShowWindow(g_app.h_pad_wnd, SW_SHOW);
    SetForegroundWindow(g_app.h_pad_wnd);
    SetFocus(g_app.h_pad_edit);
}

static void update_theme_brushes(void)
{
    if (g_app.hbr_edit_bg) DeleteObject(g_app.hbr_edit_bg);
    if (g_app.hbr_bar_bg)  DeleteObject(g_app.hbr_bar_bg);
    if (g_app.hbr_pad_bg)  DeleteObject(g_app.hbr_pad_bg);
    g_app.hbr_edit_bg = CreateSolidBrush(g_app.rctx.th.card_bg);
    g_app.hbr_bar_bg  = CreateSolidBrush(g_app.rctx.th.panel_bg);
    g_app.hbr_pad_bg  = CreateSolidBrush(g_app.dark_mode ? RGB(44, 42, 34) : RGB(255, 252, 232));
    if (g_app.h_pad_edit) InvalidateRect(g_app.h_pad_edit, NULL, TRUE);
    if (g_app.h_editor && g_app.is_richedit) {
        SendMessageW(g_app.h_editor, EM_SETBKGNDCOLOR, 0, (LPARAM)g_app.rctx.th.card_bg);
    }
    if (g_app.h_tree) {
        TreeView_SetBkColor(g_app.h_tree, g_app.rctx.th.panel_bg);
        TreeView_SetTextColor(g_app.h_tree, g_app.rctx.th.text);
        TreeView_SetLineColor(g_app.h_tree, g_app.rctx.th.border);
        InvalidateRect(g_app.h_tree, NULL, TRUE);
    }
}

static void update_window_title(void)
{
    wchar_t buf[512];
    const wchar_t *pname = (g_app.cur_proj >= 0 && g_app.cur_proj < g_app.proj_cnt)
                         ? g_app.projects[g_app.cur_proj].name : L"notes";
    if (g_app.on_home || g_app.cur_page < 0 || g_app.cur_page >= g_app.store.count) {
        _snwprintf(buf, 511, L"%ls [%ls] (%d pages)", APP_TITLE, pname, g_app.store.count);
    } else {
        _snwprintf(buf, 511, L"%ls%ls - [%ls] - %ls",
                   g_app.store.pages[g_app.cur_page].title,
                   g_app.dirty ? L" *" : L"",
                   pname,
                   APP_TITLE);
    }
    buf[511] = L'\0';
    SetWindowTextW(g_app.hwnd, buf);
}

static void update_status_bar(void)
{
    wchar_t sb[256];
    const wchar_t *ext_lbl = (g_app.store.default_ext == CS_EXT_SB) ? L".sb"
                           : (g_app.store.default_ext == CS_EXT_TXT) ? L".txt" : L".md";
    if (!g_app.h_status) return;
    if (g_app.on_home || g_app.cur_page < 0 || g_app.cur_page >= g_app.store.count) {
        _snwprintf(sb, 255, L" \u30DA\u30FC\u30B8\u6570: %d  |  \u65B0\u898F\u4FDD\u5B58\u5F62\u5F0F: %ls  |  notes: %ls",
                   g_app.store.count, ext_lbl, g_app.store.notes_dir);
    } else {
        const CsPage *p = &g_app.store.pages[g_app.cur_page];
        _snwprintf(sb, 255, L" %ls%ls  |  \u30EA\u30F3\u30AF: %d / \u88AB\u30EA\u30F3\u30AF: %d  |  Ctrl+V: \u753B\u50CF\u8CBC\u4ED8 / F3: \u30EA\u30F3\u30AF\u79FB\u52D5",
                   p->filename, g_app.dirty ? L" (\u7DE8\u96C6\u4E2D)" : L" (\u4FDD\u5B58\u6E08)",
                   p->link_cnt, p->backlink_cnt);
    }
    sb[255] = L'\0';
    SetWindowTextW(g_app.h_status, sb);
}

static void update_menu_checks(void)
{
    if (!g_app.h_menubar) return;
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_SPLIT, MF_BYCOMMAND | (g_app.view_mode == VIEW_SPLIT ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_EDIT,  MF_BYCOMMAND | (g_app.view_mode == VIEW_EDIT  ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_READ,  MF_BYCOMMAND | (g_app.view_mode == VIEW_READ  ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_DARK,  MF_BYCOMMAND | (g_app.dark_mode ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_TREE,  MF_BYCOMMAND | (g_app.show_tree ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_CLIP_WATCH, MF_BYCOMMAND | (g_app.clip_watch ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_TRAY_MIN,   MF_BYCOMMAND | (g_app.tray_minimize ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_EXT_MD,     MF_BYCOMMAND | (g_app.store.default_ext == CS_EXT_MD  ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_EXT_SB,     MF_BYCOMMAND | (g_app.store.default_ext == CS_EXT_SB  ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_EXT_TXT,    MF_BYCOMMAND | (g_app.store.default_ext == CS_EXT_TXT ? MF_CHECKED : MF_UNCHECKED));
    {
        int on_page = (!g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count);
        int pinned = on_page ? g_app.store.pages[g_app.cur_page].pinned : 0;
        CheckMenuItem(g_app.h_menubar, IDM_VIEW_PIN, MF_BYCOMMAND | (pinned ? MF_CHECKED : MF_UNCHECKED));
        EnableMenuItem(g_app.h_menubar, IDM_VIEW_PIN, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_DELETE_PAGE, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_OPEN_EXT_ED, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_INSERT_IMG, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_INSERT_HOWM, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
    }
}

static void update_toolbar_labels(void)
{
    const wchar_t *vlbl = (g_app.view_mode == VIEW_EDIT)  ? L"1\u30DA\u30A4\u30F3"
                        : (g_app.view_mode == VIEW_READ)  ? L"\u95B2\u89A7"
                                                          : L"2\u30DA\u30A4\u30F3";
    int on_page = (!g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count);
    SetWindowTextW(g_app.h_view, vlbl);
    SetWindowTextW(g_app.h_theme, g_app.dark_mode ? L"\u660E" : L"\u6697");
    if (g_app.h_img) EnableWindow(g_app.h_img, on_page ? TRUE : FALSE);
    if (on_page) {
        SetWindowTextW(g_app.h_pin, g_app.store.pages[g_app.cur_page].pinned ? L"\u2605" : L"\u2606");
        EnableWindow(g_app.h_pin, TRUE);
    } else {
        SetWindowTextW(g_app.h_pin, L"\u2606");
        EnableWindow(g_app.h_pin, FALSE);
    }
    EnableWindow(g_app.h_back, g_app.hist_pos > 0);
    EnableWindow(g_app.h_fwd, g_app.hist_pos >= 0 && g_app.hist_pos + 1 < g_app.hist_cnt);
    if (g_app.h_fmt[0])
        SetWindowTextW(g_app.h_fmt[0], g_app.fmt_syntax ? L"Cosense" : L"MD");
    if (g_app.h_view)  InvalidateRect(g_app.h_view,  NULL, FALSE);
    if (g_app.h_pin)   InvalidateRect(g_app.h_pin,   NULL, FALSE);
    if (g_app.h_theme) InvalidateRect(g_app.h_theme, NULL, FALSE);
    if (g_app.h_tree_btn) InvalidateRect(g_app.h_tree_btn, NULL, FALSE);
    if (g_app.h_home)  InvalidateRect(g_app.h_home,  NULL, FALSE);
    if (g_app.h_back)  InvalidateRect(g_app.h_back,  NULL, FALSE);
    if (g_app.h_fwd)   InvalidateRect(g_app.h_fwd,   NULL, FALSE);
    if (g_app.h_new)   InvalidateRect(g_app.h_new,   NULL, FALSE);
    if (g_app.h_grep)  InvalidateRect(g_app.h_grep,  NULL, FALSE);
    if (g_app.h_filer) InvalidateRect(g_app.h_filer, NULL, FALSE);
    if (g_app.h_howm)  InvalidateRect(g_app.h_howm,  NULL, FALSE);
    if (g_app.h_clip_btn) InvalidateRect(g_app.h_clip_btn, NULL, FALSE);
    if (g_app.h_pad_btn)  InvalidateRect(g_app.h_pad_btn,  NULL, FALSE);
    update_menu_checks();
    update_status_bar();
}

static wchar_t *get_editor_text_alloc(void)
{
    if (g_app.is_richedit) {
        GETTEXTLENGTHEX gtl;
        LONG len;
        wchar_t *buf;
        GETTEXTEX gt;
        memset(&gtl, 0, sizeof(gtl));
        gtl.flags = GTL_USECRLF | GTL_NUMCHARS;
        gtl.codepage = 1200;
        len = (LONG)SendMessageW(g_app.h_editor, EM_GETTEXTLENGTHEX, (WPARAM)&gtl, 0);
        if (len < 0) len = 0;
        buf = (wchar_t *)calloc((size_t)(len + 4), sizeof(wchar_t));
        if (!buf) return NULL;
        memset(&gt, 0, sizeof(gt));
        gt.cb = (DWORD)((len + 2) * sizeof(wchar_t));
        gt.flags = GT_USECRLF;
        gt.codepage = 1200;
        SendMessageW(g_app.h_editor, EM_GETTEXTEX, (WPARAM)&gt, (LPARAM)buf);
        return buf;
    } else {
        int len = GetWindowTextLengthW(g_app.h_editor);
        wchar_t *buf = (wchar_t *)malloc((size_t)(len + 2) * sizeof(wchar_t));
        if (!buf) return NULL;
        GetWindowTextW(g_app.h_editor, buf, len + 1);
        buf[len] = L'\0';
        return buf;
    }
}

/* -------------------------------------------------------------------------
 * Live WYSIWYG styling for RichEdit (bold, italic, headings, links, code)
 * ------------------------------------------------------------------------- */
static void re_set_range_fmt(LONG a, LONG b, DWORD mask, DWORD effects, LONG height_twips, COLORREF col, const wchar_t *face)
{
    CHARRANGE cr;
    CHARFORMAT2W cf;
    if (b <= a) return;
    cr.cpMin = a;
    cr.cpMax = b;
    SendMessageW(g_app.h_editor, EM_EXSETSEL, 0, (LPARAM)&cr);
    memset(&cf, 0, sizeof(cf));
    cf.cbSize = sizeof(cf);
    cf.dwMask = mask;
    cf.dwEffects = effects;
    cf.yHeight = height_twips;
    cf.crTextColor = col;
    if (face) {
        wcsncpy(cf.szFaceName, face, LF_FACESIZE - 1);
        cf.szFaceName[LF_FACESIZE - 1] = L'\0';
    }
    SendMessageW(g_app.h_editor, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
}

static void apply_wysiwyg_styles(void)
{
    GETTEXTLENGTHEX gtl;
    GETTEXTEX gt;
    LONG len;
    wchar_t *buf;
    CHARRANGE saved_sel;
    POINT saved_scroll = { 0, 0 };
    const CsTheme *th = &g_app.rctx.th;
    LONG pos = 0;
    int line_no = 0;
    int in_fence = 0, in_code = 0, code_ind = 0;

    if (!g_app.is_richedit || !g_app.h_editor || g_app.on_home)
        return;

    memset(&gtl, 0, sizeof(gtl));
    gtl.flags = GTL_DEFAULT | GTL_NUMCHARS;
    gtl.codepage = 1200;
    len = (LONG)SendMessageW(g_app.h_editor, EM_GETTEXTLENGTHEX, (WPARAM)&gtl, 0);
    if (len <= 0 || len > 120000) return;

    buf = (wchar_t *)calloc((size_t)(len + 4), sizeof(wchar_t));
    if (!buf) return;
    memset(&gt, 0, sizeof(gt));
    gt.cb = (DWORD)((len + 2) * sizeof(wchar_t));
    gt.flags = GT_DEFAULT;
    gt.codepage = 1200;
    SendMessageW(g_app.h_editor, EM_GETTEXTEX, (WPARAM)&gt, (LPARAM)buf);

    g_app.in_style_update = 1;
    SendMessageW(g_app.h_editor, WM_SETREDRAW, FALSE, 0);
    SendMessageW(g_app.h_editor, EM_EXGETSEL, 0, (LPARAM)&saved_sel);
    SendMessageW(g_app.h_editor, EM_GETSCROLLPOS, 0, (LPARAM)&saved_scroll);

    /* Reset base format */
    re_set_range_fmt(0, len,
                     CFM_FACE | CFM_SIZE | CFM_COLOR | CFM_BOLD | CFM_ITALIC | CFM_UNDERLINE | CFM_STRIKEOUT,
                     0, 220, th->text, L"Meiryo UI");

    while (pos < len && buf[pos]) {
        LONG ls = pos;
        LONG le = ls;
        LONG t;
        int ind = 0;
        while (le < len && buf[le] && buf[le] != L'\r' && buf[le] != L'\n') le++;

        if (line_no == 0) {
            re_set_range_fmt(ls, le, CFM_BOLD | CFM_SIZE | CFM_COLOR, CFE_BOLD, 320, th->text, NULL);
        } else {
            t = ls;
            while (t < le && (buf[t] == L' ' || buf[t] == L'\t')) { ind++; t++; }
            if (le - t >= 3 && buf[t] == L'`' && buf[t + 1] == L'`' && buf[t + 2] == L'`') {
                in_fence = !in_fence;
                re_set_range_fmt(ls, le, CFM_FACE | CFM_COLOR, 0, 200, th->text_dim, L"Consolas");
            } else if (in_fence) {
                re_set_range_fmt(ls, le, CFM_FACE | CFM_SIZE | CFM_COLOR, 0, 200, th->code_text, L"Consolas");
            } else {
                if (in_code && t < le && ind <= code_ind) in_code = 0;
                if (!in_code && le - t >= 5 && _wcsnicmp(buf + t, L"code:", 5) == 0) {
                    in_code = 1;
                    code_ind = ind;
                    re_set_range_fmt(ls, le, CFM_FACE | CFM_COLOR, 0, 200, th->text_dim, L"Consolas");
                } else if (in_code) {
                    re_set_range_fmt(ls, le, CFM_FACE | CFM_SIZE | CFM_COLOR, 0, 200, th->code_text, L"Consolas");
                } else if (t < le && buf[t] == L'#' && t + 1 < le &&
                           (buf[t + 1] == L' ' || (buf[t + 1] == L'#' && t + 2 < le && (buf[t + 2] == L' ' || (buf[t + 2] == L'#' && t + 3 < le && buf[t + 3] == L' '))))) {
                    int lvl = 0;
                    LONG hs = t;
                    while (hs < le && buf[hs] == L'#' && lvl < 3) { lvl++; hs++; }
                    re_set_range_fmt(t, hs, CFM_COLOR, 0, 220, th->text_dim, NULL);
                    re_set_range_fmt(hs, le, CFM_BOLD | CFM_SIZE, CFE_BOLD, (lvl == 1 ? 290 : (lvl == 2 ? 255 : 230)), th->text, NULL);
                } else if (t < le && buf[t] == L'>') {
                    re_set_range_fmt(t, le, CFM_COLOR | CFM_ITALIC, CFE_ITALIC, 220, th->text_dim, NULL);
                } else {
                    LONG q = t;
                    while (q < le) {
                        if (buf[q] == L'`') {
                            LONG ce = q + 1;
                            while (ce < le && buf[ce] != L'`') ce++;
                            if (ce < le && ce > q + 1) {
                                re_set_range_fmt(q, ce + 1, CFM_FACE | CFM_COLOR, 0, 200, th->code_text, L"Consolas");
                                q = ce + 1;
                                continue;
                            }
                        } else if (buf[q] == L'*' && q + 1 < le && buf[q + 1] == L'*') {
                            LONG be = q + 2;
                            while (be + 1 < le && !(buf[be] == L'*' && buf[be + 1] == L'*')) be++;
                            if (be + 1 < le && be > q + 2) {
                                re_set_range_fmt(q, q + 2, CFM_COLOR, 0, 220, th->text_dim, NULL);
                                re_set_range_fmt(q + 2, be, CFM_BOLD, CFE_BOLD, 220, th->text, NULL);
                                re_set_range_fmt(be, be + 2, CFM_COLOR, 0, 220, th->text_dim, NULL);
                                q = be + 2;
                                continue;
                            }
                        } else if (buf[q] == L'~' && q + 1 < le && buf[q + 1] == L'~') {
                            LONG se = q + 2;
                            while (se + 1 < le && !(buf[se] == L'~' && buf[se + 1] == L'~')) se++;
                            if (se + 1 < le && se > q + 2) {
                                re_set_range_fmt(q + 2, se, CFM_STRIKEOUT | CFM_COLOR, CFE_STRIKEOUT, 220, th->text_dim, NULL);
                                q = se + 2;
                                continue;
                            }
                        } else if (buf[q] == L'[' && q + 1 < le && buf[q + 1] == L'[') {
                            LONG ce = q + 2;
                            while (ce + 1 < le && !(buf[ce] == L']' && buf[ce + 1] == L']')) ce++;
                            if (ce + 1 < le && ce > q + 2) {
                                wchar_t tgt[CS_MAX_TITLE];
                                LONG n = ce - (q + 2);
                                int ex;
                                if (n >= CS_MAX_TITLE) n = CS_MAX_TITLE - 1;
                                memcpy(tgt, buf + q + 2, (size_t)n * sizeof(wchar_t));
                                tgt[n] = L'\0';
                                ex = (cs_store_find(&g_app.store, tgt) >= 0);
                                re_set_range_fmt(q, q + 2, CFM_COLOR, 0, 220, th->text_dim, NULL);
                                re_set_range_fmt(q + 2, ce, CFM_COLOR | CFM_UNDERLINE, CFE_UNDERLINE, 220, ex ? th->link : th->link_missing, NULL);
                                re_set_range_fmt(ce, ce + 2, CFM_COLOR, 0, 220, th->text_dim, NULL);
                                q = ce + 2;
                                continue;
                            }
                        } else if (buf[q] == L'[') {
                            LONG ce = q + 1;
                            while (ce < le && buf[ce] != L']') ce++;
                            if (ce < le && ce > q + 1) {
                                if ((buf[q + 1] == L'*' || buf[q + 1] == L'/' || buf[q + 1] == L'-' || buf[q + 1] == L'_') &&
                                    wcschr(buf + q + 1, L' ') != NULL && (wcschr(buf + q + 1, L' ') - buf) < ce) {
                                    LONG sp = (LONG)(wcschr(buf + q + 1, L' ') - buf);
                                    re_set_range_fmt(q, sp + 1, CFM_COLOR, 0, 220, th->text_dim, NULL);
                                    re_set_range_fmt(ce, ce + 1, CFM_COLOR, 0, 220, th->text_dim, NULL);
                                    if (buf[q + 1] == L'*') {
                                        int st = (int)(sp - (q + 1));
                                        re_set_range_fmt(sp + 1, ce, CFM_BOLD | CFM_SIZE, CFE_BOLD,
                                                         (st >= 3 ? 290 : (st == 2 ? 255 : 220)), th->text, NULL);
                                    } else if (buf[q + 1] == L'/') {
                                        re_set_range_fmt(sp + 1, ce, CFM_ITALIC, CFE_ITALIC, 220, th->text, NULL);
                                    } else if (buf[q + 1] == L'-') {
                                        re_set_range_fmt(sp + 1, ce, CFM_STRIKEOUT | CFM_COLOR, CFE_STRIKEOUT, 220, th->text_dim, NULL);
                                    } else if (buf[q + 1] == L'_') {
                                        re_set_range_fmt(sp + 1, ce, CFM_UNDERLINE, CFE_UNDERLINE, 220, th->text, NULL);
                                    }
                                } else if (!(ce == q + 2 && (buf[q + 1] == L' ' || buf[q + 1] == L'x' || buf[q + 1] == L'X'))) {
                                    wchar_t tgt[CS_MAX_TITLE];
                                    LONG n = ce - (q + 1);
                                    int ex;
                                    if (n >= CS_MAX_TITLE) n = CS_MAX_TITLE - 1;
                                    memcpy(tgt, buf + q + 1, (size_t)n * sizeof(wchar_t));
                                    tgt[n] = L'\0';
                                    ex = (_wcsnicmp(tgt, L"http://", 7) == 0 || _wcsnicmp(tgt, L"https://", 8) == 0 ||
                                          cs_store_find(&g_app.store, tgt) >= 0);
                                    re_set_range_fmt(q, q + 1, CFM_COLOR, 0, 220, th->text_dim, NULL);
                                    re_set_range_fmt(q + 1, ce, CFM_COLOR | CFM_UNDERLINE, CFE_UNDERLINE, 220, ex ? th->link : th->link_missing, NULL);
                                    re_set_range_fmt(ce, ce + 1, CFM_COLOR, 0, 220, th->text_dim, NULL);
                                }
                                q = ce + 1;
                                continue;
                            }
                        } else if (buf[q] == L'#' && (q == t || buf[q - 1] == L' ' || buf[q - 1] == L'\t') &&
                                   q + 1 < le && buf[q + 1] != L'#' && buf[q + 1] != L' ' && buf[q + 1] != L'\t') {
                            LONG te = q + 1;
                            while (te < le && buf[te] != L' ' && buf[te] != L'\t' && buf[te] != L'[' && buf[te] != L']') te++;
                            if (te > q + 1) {
                                re_set_range_fmt(q, te, CFM_COLOR, 0, 220, th->link, NULL);
                                q = te;
                                continue;
                            }
                        }
                        q++;
                    }
                }
            }
        }

        line_no++;
        pos = le;
        if (pos < len && buf[pos] == L'\r') pos++;
        if (pos < len && buf[pos] == L'\n') pos++;
    }

    SendMessageW(g_app.h_editor, EM_EXSETSEL, 0, (LPARAM)&saved_sel);
    SendMessageW(g_app.h_editor, EM_SETSCROLLPOS, 0, (LPARAM)&saved_scroll);
    SendMessageW(g_app.h_editor, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_app.h_editor, NULL, FALSE);
    g_app.in_style_update = 0;
    free(buf);
}

static void sync_live_preview_from_editor(void)
{
    int had_strip = !IsRectEmpty(&g_app.rc_imgstrip);
    int want_strip;
    free(g_app.live_text);
    g_app.live_text = get_editor_text_alloc();
    want_strip = (!g_app.on_home && g_app.view_mode == VIEW_EDIT &&
                  cs_count_page_images(&g_app.store, g_app.live_text) > 0);
    if (had_strip != want_strip)
        layout_controls();
    if (!IsRectEmpty(&g_app.rc_preview))
        InvalidateRect(g_app.hwnd, &g_app.rc_preview, FALSE);
    if (!IsRectEmpty(&g_app.rc_imgstrip))
        InvalidateRect(g_app.hwnd, &g_app.rc_imgstrip, FALSE);
}

static void record_cur_file_mtime(void)
{
    WIN32_FILE_ATTRIBUTE_DATA fad;
    wchar_t full[MAX_PATH * 2];
    memset(&g_app.cur_file_mtime, 0, sizeof(g_app.cur_file_mtime));
    if (g_app.on_home || g_app.cur_page < 0 || g_app.cur_page >= g_app.store.count)
        return;
    _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls",
               g_app.store.notes_dir, g_app.store.pages[g_app.cur_page].filename);
    full[MAX_PATH * 2 - 1] = L'\0';
    if (GetFileAttributesExW(full, GetFileExInfoStandard, &fad))
        g_app.cur_file_mtime = fad.ftLastWriteTime;
}

static void open_page_in_external_editor(int page_idx)
{
    wchar_t full[MAX_PATH * 2];
    const wchar_t *q;
    if (page_idx < 0 || page_idx >= g_app.store.count)
        return;
    if (!g_app.on_home && page_idx == g_app.cur_page)
        flush_current_page();

    _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls",
               g_app.store.notes_dir, g_app.store.pages[page_idx].filename);
    full[MAX_PATH * 2 - 1] = L'\0';
    for (q = full; *q; q++) {
        if (*q < 0x20 || *q == L'"') return;
    }

    if (!g_app.ext_editor[0]) {
        ShellExecuteW(g_app.hwnd, L"open", full, NULL, g_app.store.notes_dir, SW_SHOWNORMAL);
        return;
    }

    {
        wchar_t cmd[MAX_PATH * 6];
        const wchar_t *p = g_app.ext_editor;
        size_t o = 0, cap = MAX_PATH * 6 - 1;
        size_t flen = wcslen(full);
        int replaced = 0;

        /* If ext_editor is a bare path with spaces and no quotes/%s, quote it */
        if (wcschr(p, L' ') && p[0] != L'"' && !wcsstr(p, L"%s") && !wcsstr(p, L"%1") &&
            GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) {
            _snwprintf(cmd, cap, L"\"%ls\" \"%ls\"", p, full);
            cmd[cap] = L'\0';
        } else {
            while (*p && o < cap) {
                if (p[0] == L'%' && (p[1] == L's' || p[1] == L'1')) {
                    if (o + flen < cap) {
                        memcpy(cmd + o, full, flen * sizeof(wchar_t));
                        o += flen;
                    }
                    p += 2;
                    replaced = 1;
                } else {
                    cmd[o++] = *p++;
                }
            }
            if (!replaced && o + flen + 4 < cap) {
                cmd[o++] = L' ';
                cmd[o++] = L'"';
                memcpy(cmd + o, full, flen * sizeof(wchar_t));
                o += flen;
                cmd[o++] = L'"';
            }
            cmd[o] = L'\0';
        }

        {
            STARTUPINFOW si;
            PROCESS_INFORMATION pi;
            memset(&si, 0, sizeof(si));
            memset(&pi, 0, sizeof(pi));
            si.cb = sizeof(si);
            if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, 0, NULL, g_app.store.notes_dir, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            } else {
                ShellExecuteW(g_app.hwnd, L"open", g_app.ext_editor, full, g_app.store.notes_dir, SW_SHOWNORMAL);
            }
        }
    }
}

static void check_external_file_reload(void)
{
    WIN32_FILE_ATTRIBUTE_DATA fad;
    wchar_t full[MAX_PATH * 2];
    HANDLE h;
    LARGE_INTEGER fsz;
    char *raw;
    DWORD rd = 0;
    const char *p;
    int need;
    wchar_t *w;

    if (g_app.on_home || g_app.cur_page < 0 || g_app.cur_page >= g_app.store.count || g_app.dirty)
        return;

    _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls",
               g_app.store.notes_dir, g_app.store.pages[g_app.cur_page].filename);
    full[MAX_PATH * 2 - 1] = L'\0';
    if (!GetFileAttributesExW(full, GetFileExInfoStandard, &fad))
        return;
    if (fad.ftLastWriteTime.dwLowDateTime == g_app.cur_file_mtime.dwLowDateTime &&
        fad.ftLastWriteTime.dwHighDateTime == g_app.cur_file_mtime.dwHighDateTime)
        return;

    h = CreateFileW(full, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    if (!GetFileSizeEx(h, &fsz) || fsz.QuadPart < 0 || fsz.QuadPart > (16LL << 20)) {
        CloseHandle(h);
        return;
    }
    raw = (char *)malloc((size_t)fsz.QuadPart + 1);
    if (!raw) { CloseHandle(h); return; }
    if (fsz.QuadPart > 0) ReadFile(h, raw, (DWORD)fsz.QuadPart, &rd, NULL);
    raw[rd] = '\0';
    CloseHandle(h);

    w = cs_decode_text_auto(raw, (size_t)rd);
    if (w) {
        cs_store_save_page(&g_app.store, g_app.cur_page, w);
        free(w);
        open_page_by_index(g_app.cur_page, 0);
    }
    (void)p; (void)need;
    free(raw);
}

static void do_select_external_editor(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2];
    wcsncpy(path, g_app.ext_editor, MAX_PATH * 2 - 1);
    path[MAX_PATH * 2 - 1] = L'\0';
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"Executable (*.exe;*.cmd;*.bat)\0*.exe;*.cmd;*.bat\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        wcsncpy(g_app.ext_editor, path, MAX_PATH * 2 - 1);
        g_app.ext_editor[MAX_PATH * 2 - 1] = L'\0';
        save_ini();
    }
}

static void do_select_external_filer(void)
{
    wchar_t buf[MAX_PATH * 2];
    if (prompt_text_dialog(g_app.hwnd,
            L"\u5916\u90E8\u30D5\u30A1\u30A4\u30E9\u30FC\u3092\u6307\u5B9A",
            L"\u30B3\u30DE\u30F3\u30C9 (%s \u304C\u5BFE\u8C61\u30D1\u30B9\u3002\u4F8B: ppcw.exe -r -k *jumppath \"%s\" -entry):",
            buf, MAX_PATH * 2)) {
        wcsncpy(g_app.ext_filer, buf, MAX_PATH * 2 - 1);
        g_app.ext_filer[MAX_PATH * 2 - 1] = L'\0';
        save_ini();
    }
}

static void open_in_external_filer(void)
{
    wchar_t target[MAX_PATH * 2];
    int has_file = 0;

    flush_current_page();
    if (!g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count) {
        _snwprintf(target, MAX_PATH * 2 - 1, L"%ls\\%ls",
                   g_app.store.notes_dir, g_app.store.pages[g_app.cur_page].filename);
        target[MAX_PATH * 2 - 1] = L'\0';
        has_file = 1;
    } else {
        wcsncpy(target, g_app.store.notes_dir, MAX_PATH * 2 - 1);
        target[MAX_PATH * 2 - 1] = L'\0';
    }

    if (!g_app.ext_filer[0]) {
        if (has_file) {
            wchar_t arg[MAX_PATH * 2 + 16];
            _snwprintf(arg, MAX_PATH * 2 + 15, L"/select,\"%ls\"", target);
            arg[MAX_PATH * 2 + 15] = L'\0';
            ShellExecuteW(g_app.hwnd, L"open", L"explorer.exe", arg, NULL, SW_SHOWNORMAL);
        } else {
            ShellExecuteW(g_app.hwnd, L"open", target, NULL, NULL, SW_SHOWNORMAL);
        }
        return;
    }

    {
        wchar_t cmd[MAX_PATH * 4];
        const wchar_t *ph = wcsstr(g_app.ext_filer, L"%s");
        STARTUPINFOW si;
        PROCESS_INFORMATION pi;
        if (ph) {
            size_t pre = (size_t)(ph - g_app.ext_filer);
            if (pre >= MAX_PATH * 2) pre = MAX_PATH * 2 - 1;
            memcpy(cmd, g_app.ext_filer, pre * sizeof(wchar_t));
            cmd[pre] = L'\0';
            wcsncat(cmd, target, MAX_PATH * 4 - wcslen(cmd) - 1);
            wcsncat(cmd, ph + 2, MAX_PATH * 4 - wcslen(cmd) - 1);
        } else {
            _snwprintf(cmd, MAX_PATH * 4 - 1, L"\"%ls\" \"%ls\"", g_app.ext_filer, target);
            cmd[MAX_PATH * 4 - 1] = L'\0';
        }
        memset(&si, 0, sizeof(si));
        si.cb = sizeof(si);
        memset(&pi, 0, sizeof(pi));
        if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        } else {
            ShellExecuteW(g_app.hwnd, L"open", g_app.store.notes_dir, NULL, NULL, SW_SHOWNORMAL);
        }
    }
}

static void draw_toolbar_icon_button(const DRAWITEMSTRUCT *dis)
{
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    int pressed = (dis->itemState & ODS_SELECTED) ? 1 : 0;
    int disabled = (dis->itemState & ODS_DISABLED) ? 1 : 0;
    int id = (int)dis->CtlID;
    COLORREF bg = pressed ? g_app.rctx.th.link : g_app.rctx.th.card_bg;
    COLORREF fg = disabled ? g_app.rctx.th.text_dim : (pressed ? RGB(255, 255, 255) : g_app.rctx.th.text);
    COLORREF bd = g_app.rctx.th.border;
    int cx = (rc.left + rc.right) / 2 + (pressed ? 1 : 0);
    int cy = (rc.top + rc.bottom) / 2 + (pressed ? 1 : 0);
    HBRUSH hbr = CreateSolidBrush(bg);
    HPEN hpen_b = CreatePen(PS_SOLID, 1, bd);
    HPEN hpen = CreatePen(PS_SOLID, 1, fg);
    HPEN hpen2 = CreatePen(PS_SOLID, 2, fg);
    HGDIOBJ old_b = SelectObject(hdc, hbr);
    HGDIOBJ old_p = SelectObject(hdc, hpen_b);

    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 5, 5);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));
    SelectObject(hdc, hpen);

    if (id == IDC_BTN_TREE) {
        HBRUSH sb = CreateSolidBrush(g_app.show_tree ? g_app.rctx.th.link : bg);
        Rectangle(hdc, cx - 6, cy - 5, cx + 7, cy + 5);
        SelectObject(hdc, sb);
        Rectangle(hdc, cx - 6, cy - 5, cx - 1, cy + 5);
        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        MoveToEx(hdc, cx + 1, cy - 2, NULL); LineTo(hdc, cx + 5, cy - 2);
        MoveToEx(hdc, cx + 1, cy + 1, NULL); LineTo(hdc, cx + 5, cy + 1);
        DeleteObject(sb);
    } else if (id == IDC_BTN_HOME) {
        POINT roof[3] = { {cx - 6, cy}, {cx, cy - 6}, {cx + 6, cy} };
        SelectObject(hdc, hpen2);
        Polyline(hdc, roof, 3);
        SelectObject(hdc, hpen);
        Rectangle(hdc, cx - 4, cy, cx + 5, cy + 6);
    } else if (id == IDC_BTN_BACK) {
        POINT arr[3] = { {cx + 2, cy - 5}, {cx - 3, cy}, {cx + 2, cy + 5} };
        SelectObject(hdc, hpen2);
        Polyline(hdc, arr, 3);
    } else if (id == IDC_BTN_FWD) {
        POINT arr[3] = { {cx - 2, cy - 5}, {cx + 3, cy}, {cx - 2, cy + 5} };
        SelectObject(hdc, hpen2);
        Polyline(hdc, arr, 3);
    } else if (id == IDC_BTN_NEW) {
        SelectObject(hdc, hpen2);
        MoveToEx(hdc, cx - 5, cy, NULL); LineTo(hdc, cx + 6, cy);
        MoveToEx(hdc, cx, cy - 5, NULL); LineTo(hdc, cx, cy + 6);
    } else if (id == IDC_BTN_GREP) {
        SelectObject(hdc, hpen2);
        Ellipse(hdc, cx - 6, cy - 6, cx + 3, cy + 3);
        MoveToEx(hdc, cx + 2, cy + 2, NULL); LineTo(hdc, cx + 6, cy + 6);
    } else if (id == IDC_BTN_FILER) {
        POINT tab[4] = { {cx - 6, cy - 3}, {cx - 6, cy - 5}, {cx - 1, cy - 5}, {cx + 1, cy - 3} };
        Polyline(hdc, tab, 4);
        Rectangle(hdc, cx - 6, cy - 3, cx + 7, cy + 5);
    } else if (id == IDC_BTN_HOWM) {
        POINT chk[3] = { {cx - 3, cy + 1}, {cx - 1, cy + 3}, {cx + 4, cy - 2} };
        Rectangle(hdc, cx - 6, cy - 5, cx + 7, cy + 6);
        MoveToEx(hdc, cx - 6, cy - 2, NULL); LineTo(hdc, cx + 7, cy - 2);
        SelectObject(hdc, hpen2);
        Polyline(hdc, chk, 3);
    } else if (id == IDC_BTN_CLIP) {
        HBRUSH cb = CreateSolidBrush(g_app.clip_watch ? g_app.rctx.th.card_pin_bar : bg);
        SelectObject(hdc, cb);
        Rectangle(hdc, cx - 5, cy - 4, cx + 6, cy + 6);
        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, cx - 2, cy - 6, cx + 3, cy - 3);
        MoveToEx(hdc, cx - 2, cy, NULL); LineTo(hdc, cx + 3, cy);
        MoveToEx(hdc, cx - 2, cy + 3, NULL); LineTo(hdc, cx + 2, cy + 3);
        DeleteObject(cb);
    } else if (id == IDC_BTN_PAD) {
        Rectangle(hdc, cx - 4, cy - 6, cx + 6, cy + 4);
        Rectangle(hdc, cx - 6, cy - 4, cx + 4, cy + 6);
        MoveToEx(hdc, cx - 3, cy - 1, NULL); LineTo(hdc, cx + 2, cy - 1);
        MoveToEx(hdc, cx - 3, cy + 2, NULL); LineTo(hdc, cx + 1, cy + 2);
    } else if (id == IDC_BTN_VIEW) {
        Rectangle(hdc, cx - 6, cy - 5, cx + 7, cy + 5);
        if (g_app.view_mode == VIEW_SPLIT) {
            MoveToEx(hdc, cx, cy - 5, NULL); LineTo(hdc, cx, cy + 5);
        } else if (g_app.view_mode == VIEW_READ) {
            MoveToEx(hdc, cx - 3, cy - 2, NULL); LineTo(hdc, cx + 4, cy - 2);
            MoveToEx(hdc, cx - 3, cy + 1, NULL); LineTo(hdc, cx + 2, cy + 1);
        } else {
            MoveToEx(hdc, cx - 3, cy + 2, NULL); LineTo(hdc, cx + 3, cy - 2);
        }
    } else if (id == IDC_BTN_PIN) {
        int pinned = (!g_app.on_home && g_app.cur_page >= 0 &&
                      g_app.cur_page < g_app.store.count && g_app.store.pages[g_app.cur_page].pinned);
        HBRUSH pb = CreateSolidBrush(pinned ? g_app.rctx.th.card_pin_bar : bg);
        SelectObject(hdc, pb);
        Ellipse(hdc, cx - 4, cy - 5, cx + 5, cy + 2);
        MoveToEx(hdc, cx, cy + 2, NULL); LineTo(hdc, cx, cy + 6);
        SelectObject(hdc, old_b);
        DeleteObject(pb);
    } else if (id == IDC_BTN_THEME) {
        SelectObject(hdc, hpen2);
        if (g_app.dark_mode) {
            Ellipse(hdc, cx - 3, cy - 3, cx + 4, cy + 4);
            MoveToEx(hdc, cx, cy - 6, NULL); LineTo(hdc, cx, cy - 5);
            MoveToEx(hdc, cx, cy + 5, NULL); LineTo(hdc, cx, cy + 6);
            MoveToEx(hdc, cx - 6, cy, NULL); LineTo(hdc, cx - 5, cy);
            MoveToEx(hdc, cx + 5, cy, NULL); LineTo(hdc, cx + 6, cy);
        } else {
            Arc(hdc, cx - 5, cy - 5, cx + 5, cy + 5, cx + 1, cy - 5, cx + 5, cy + 2);
        }
    }

    SelectObject(hdc, old_p);
    SelectObject(hdc, old_b);
    DeleteObject(hbr);
    DeleteObject(hpen_b);
    DeleteObject(hpen);
    DeleteObject(hpen2);
}

static void add_toolbar_tooltip(HWND hTT, HWND hOwner, HWND hCtrl, const wchar_t *text)
{
    TOOLINFOW ti;
    if (!hTT || !hCtrl || !text) return;
    memset(&ti, 0, sizeof(ti));
    ti.cbSize = TTTOOLINFOW_V1_SIZE;
    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    ti.hwnd = hOwner;
    ti.uId = (UINT_PTR)hCtrl;
    ti.lpszText = (LPWSTR)text;
    if (!SendMessageW(hTT, TTM_ADDTOOLW, 0, (LPARAM)&ti)) {
        ti.cbSize = sizeof(ti);
        SendMessageW(hTT, TTM_ADDTOOLW, 0, (LPARAM)&ti);
    }
}

static void flush_current_page(void)
{
    if (!g_app.dirty || g_app.on_home || g_app.cur_page < 0 || g_app.cur_page >= g_app.store.count)
        return;
    {
        wchar_t *old_b = g_app.store.pages[g_app.cur_page].body
                       ? _wcsdup(g_app.store.pages[g_app.cur_page].body) : NULL;
        wchar_t *txt = get_editor_text_alloc();
        if (txt) {
            cs_store_save_page(&g_app.store, g_app.cur_page, txt);
            db_cache_record_save(&g_app.db, &g_app.store.pages[g_app.cur_page], old_b);
            free(txt);
        }
        free(old_b);
    }
    g_app.dirty = 0;
    KillTimer(g_app.hwnd, TIMER_AUTOSAVE);
    record_cur_file_mtime();
    cs_hop_result_free(&g_app.hops);
    cs_store_get_hops(&g_app.store, g_app.cur_page, &g_app.hops);
    update_window_title();
    update_status_bar();
    InvalidateRect(g_app.hwnd, &g_app.rc_hops, FALSE);
    InvalidateRect(g_app.hwnd, &g_app.rc_preview, FALSE);
}

static void refresh_query(void)
{
    if (g_app.store.count + 16 > g_app.query_cap) {
        g_app.query_cap = g_app.store.count + 64;
        g_app.query_idx = (int *)realloc(g_app.query_idx, (size_t)g_app.query_cap * sizeof(int));
    }
    if (!g_app.query_idx) {
        g_app.query_cnt = 0;
        return;
    }
    g_app.query_cnt = cs_store_query(&g_app.store, g_app.query_text, g_app.sort_mode,
                                     g_app.query_idx, g_app.query_cap);
    if (g_app.query_text[0] && ext_migemo_is_ready()) {
        int i, j;
        for (i = 0; i < g_app.store.count && g_app.query_cnt < g_app.query_cap; i++) {
            int exists = 0;
            for (j = 0; j < g_app.query_cnt; j++) {
                if (g_app.query_idx[j] == i) { exists = 1; break; }
            }
            if (!exists && ext_page_matches_migemo(&g_app.store.pages[i], g_app.query_text))
                g_app.query_idx[g_app.query_cnt++] = i;
        }
    }
    g_app.grid_scroll = 0;
    InvalidateRect(g_app.hwnd, &g_app.rc_grid, FALSE);
}

static void show_home(void)
{
    ac_close();
    flush_current_page();
    g_app.on_home = 1;
    g_app.cur_page = -1;
    refresh_query();
    layout_controls();
    update_toolbar_labels();
    update_window_title();
    InvalidateRect(g_app.hwnd, NULL, FALSE);
}

static void open_page_by_index(int idx, int push_hist)
{
    if (idx < 0 || idx >= g_app.store.count) return;
    ac_close();
    flush_current_page();

    g_app.on_home = 0;
    g_app.cur_page = idx;
    g_app.dirty = 0;
    g_app.prev_scroll = 0;
    g_app.hops_scroll = 0;

    if (push_hist) {
        if (g_app.hist_pos < 0 || g_app.hist[g_app.hist_pos] != idx) {
            if (g_app.hist_pos + 1 < 128) {
                g_app.hist_pos++;
                g_app.hist[g_app.hist_pos] = idx;
                g_app.hist_cnt = g_app.hist_pos + 1;
            } else {
                memmove(&g_app.hist[0], &g_app.hist[1], 127 * sizeof(int));
                g_app.hist[127] = idx;
                g_app.hist_pos = 127;
                g_app.hist_cnt = 128;
            }
        }
    }

    g_app.in_style_update = 1;
    SetWindowTextW(g_app.h_editor, g_app.store.pages[idx].body ? g_app.store.pages[idx].body : L"");
    g_app.in_style_update = 0;
    apply_wysiwyg_styles();
    record_cur_file_mtime();
    free(g_app.live_text);
    g_app.live_text = _wcsdup(g_app.store.pages[idx].body ? g_app.store.pages[idx].body : L"");
    cs_hop_result_free(&g_app.hops);
    cs_store_get_hops(&g_app.store, idx, &g_app.hops);

    layout_controls();
    update_toolbar_labels();
    update_window_title();
    if (g_app.view_mode != VIEW_READ)
        SetFocus(g_app.h_editor);
    InvalidateRect(g_app.hwnd, NULL, FALSE);
}

static void open_page_by_title(const wchar_t *title, int push_hist)
{
    int idx;
    if (!title || !title[0]) return;
    if (_wcsnicmp(title, L"http://", 7) == 0 || _wcsnicmp(title, L"https://", 8) == 0) {
        ShellExecuteW(g_app.hwnd, L"open", title, NULL, NULL, SW_SHOWNORMAL);
        return;
    }
    if (wcsncmp(title, L">>>", 3) == 0) {
        const wchar_t *kw = title + 3;
        while (*kw == L' ' || *kw == L'\t') kw++;
        show_grep_window();
        if (g_app.h_grep_edit) {
            SetWindowTextW(g_app.h_grep_edit, kw);
            grep_run_search();
        }
        return;
    }
    flush_current_page();
    {
        int prev_cnt = g_app.store.count;
        idx = cs_store_create_or_open(&g_app.store, title, L"");
        if (g_app.store.count != prev_cnt)
            refresh_tree();
    }
    if (idx >= 0)
        open_page_by_index(idx, push_hist);
}

static void create_new_page_prompt(void)
{
    wchar_t title[CS_MAX_TITLE];
    GetWindowTextW(g_app.h_srch, title, CS_MAX_TITLE);
    if (!title[0]) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        _snwprintf(title, CS_MAX_TITLE - 1, L"%04d-%02d-%02d %02d:%02d",
                   st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
        title[CS_MAX_TITLE - 1] = L'\0';
    }
    open_page_by_title(title, 1);
}

/* -------------------------------------------------------------------------
 * Autocomplete popup for `[Link]` in editor
 * ------------------------------------------------------------------------- */
static void ac_close(void)
{
    if (g_app.ac_open) {
        ShowWindow(g_app.h_ac_list, SW_HIDE);
        g_app.ac_open = 0;
        g_app.ac_bracket_pos = -1;
    }
}

static void ac_update(void)
{
    DWORD s = 0, e = 0;
    wchar_t *txt;
    int pos, lb, i, added = 0;
    wchar_t prefix[CS_MAX_TITLE];
    POINT pt;

    if (g_app.on_home || g_app.view_mode == VIEW_READ) {
        ac_close();
        return;
    }

    SendMessageW(g_app.h_editor, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    if (s != e) { ac_close(); return; }
    pos = (int)s;

    txt = get_editor_text_alloc();
    if (!txt) { ac_close(); return; }

    /* Find '[' on current line before caret */
    lb = pos - 1;
    while (lb >= 0 && txt[lb] != L'\r' && txt[lb] != L'\n' && txt[lb] != L']' && txt[lb] != L'[')
        lb--;
    if (lb < 0 || txt[lb] != L'[') {
        free(txt);
        ac_close();
        return;
    }

    {
        int plen = pos - (lb + 1);
        if (plen < 0 || plen >= CS_MAX_TITLE - 1) {
            free(txt);
            ac_close();
            return;
        }
        memcpy(prefix, txt + lb + 1, (size_t)plen * sizeof(wchar_t));
        prefix[plen] = L'\0';
        /* Don't autocomplete decoration tags like [* ... */
        if (plen > 0 && (prefix[0] == L'*' || prefix[0] == L'/' || prefix[0] == L'-' || prefix[0] == L'_')) {
            free(txt);
            ac_close();
            return;
        }
    }
    free(txt);

    SendMessageW(g_app.h_ac_list, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_app.store.count && added < 16; i++) {
        const wchar_t *t = g_app.store.pages[i].title;
        if (!prefix[0] || wcsstr(t, prefix) != NULL || _wcsnicmp(t, prefix, wcslen(prefix)) == 0) {
            SendMessageW(g_app.h_ac_list, LB_ADDSTRING, 0, (LPARAM)t);
            added++;
        }
    }

    if (added == 0) {
        ac_close();
        return;
    }

    SendMessageW(g_app.h_ac_list, LB_SETCURSEL, 0, 0);
    g_app.ac_bracket_pos = lb;
    g_app.ac_open = 1;

    /* Position popup near caret */
    {
        int h_pop = added * 18 + 6;
        if (h_pop > 180) h_pop = 180;
        if (g_app.is_richedit) {
            pt.x = 20; pt.y = 40;
            SendMessageW(g_app.h_editor, EM_POSFROMCHAR, (WPARAM)&pt, (LPARAM)pos);
            pt.y += 18;
        } else {
            LRESULT cp = SendMessageW(g_app.h_editor, EM_POSFROMCHAR, (WPARAM)pos, 0);
            pt.x = (short)LOWORD(cp);
            pt.y = (short)HIWORD(cp) + 18;
        }
        if (pt.x < 0) pt.x = 20;
        if (pt.y < 0) pt.y = 40;
        ClientToScreen(g_app.h_editor, &pt);
        SetWindowPos(g_app.h_ac_list, HWND_TOPMOST, pt.x, pt.y, 260, h_pop, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
}

static void ac_commit(void)
{
    int sel;
    wchar_t item[CS_MAX_TITLE], repl[CS_MAX_TITLE + 4];
    DWORD s = 0, e = 0;
    if (!g_app.ac_open) return;
    sel = (int)SendMessageW(g_app.h_ac_list, LB_GETCURSEL, 0, 0);
    if (sel < 0) { ac_close(); return; }
    SendMessageW(g_app.h_ac_list, LB_GETTEXT, (WPARAM)sel, (LPARAM)item);
    SendMessageW(g_app.h_editor, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    {
        wchar_t *txt = get_editor_text_alloc();
        int is_double = (txt && g_app.ac_bracket_pos > 0 && txt[g_app.ac_bracket_pos - 1] == L'[') ? 1 : 0;
        free(txt);
        _snwprintf(repl, CS_MAX_TITLE + 3, is_double ? L"%ls]]" : L"%ls]", item);
        repl[CS_MAX_TITLE + 3] = L'\0';
    }
    SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)(g_app.ac_bracket_pos + 1), (LPARAM)s);
    SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)repl);
    ac_close();
}

/* -------------------------------------------------------------------------
 * Editor subclass (Tab indent, Enter bullet continuation, Ctrl+Click link, Ctrl+V image)
 * ------------------------------------------------------------------------- */
static void editor_wrap_selection(const wchar_t *pre, const wchar_t *suf, const wchar_t *placeholder)
{
    DWORD s = 0, e = 0;
    wchar_t *txt;
    size_t plen, slen;
    if (g_app.on_home) return;
    if (g_app.view_mode == VIEW_READ) {
        g_app.view_mode = VIEW_SPLIT;
        layout_controls();
        update_toolbar_labels();
    }
    SetFocus(g_app.h_editor);
    SendMessageW(g_app.h_editor, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    plen = wcslen(pre);
    slen = wcslen(suf);
    if (e > s) {
        /* Read selected text via clipboard-free EM_GETSELTEXT or buffer */
        wchar_t *sel = (wchar_t *)calloc((size_t)(e - s + 4), sizeof(wchar_t));
        if (sel) {
            if (g_app.is_richedit) {
                SendMessageW(g_app.h_editor, EM_GETSELTEXT, 0, (LPARAM)sel);
            } else {
                txt = get_editor_text_alloc();
                if (txt && e <= wcslen(txt)) {
                    memcpy(sel, txt + s, (size_t)(e - s) * sizeof(wchar_t));
                    sel[e - s] = L'\0';
                }
                free(txt);
            }
            {
                size_t mlen = wcslen(sel);
                wchar_t *out = (wchar_t *)malloc((plen + mlen + slen + 2) * sizeof(wchar_t));
                if (out) {
                    swprintf(out, plen + mlen + slen + 1, L"%ls%ls%ls", pre, sel, suf);
                    SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)out);
                    free(out);
                }
            }
            free(sel);
        }
    } else {
        size_t phlen = placeholder ? wcslen(placeholder) : 0;
        wchar_t *out = (wchar_t *)malloc((plen + phlen + slen + 2) * sizeof(wchar_t));
        if (out) {
            swprintf(out, plen + phlen + slen + 1, L"%ls%ls%ls", pre, placeholder ? placeholder : L"", suf);
            SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)out);
            SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)(s + plen), (LPARAM)(s + plen + phlen));
            free(out);
        }
    }
    apply_wysiwyg_styles();
}

static void editor_prefix_current_line(const wchar_t *prefix)
{
    DWORD s = 0, e = 0;
    int line, lstart;
    if (g_app.on_home) return;
    if (g_app.view_mode == VIEW_READ) {
        g_app.view_mode = VIEW_SPLIT;
        layout_controls();
        update_toolbar_labels();
    }
    SetFocus(g_app.h_editor);
    SendMessageW(g_app.h_editor, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    line = (int)SendMessageW(g_app.h_editor, EM_LINEFROMCHAR, (WPARAM)s, 0);
    lstart = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)line, 0);
    if (lstart < 0) return;
    SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)lstart, (LPARAM)lstart);
    SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)prefix);
    SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)(s + wcslen(prefix)), (LPARAM)(e + wcslen(prefix)));
    apply_wysiwyg_styles();
}

static void do_insert_text_file_body(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"";
    if (g_app.on_home) return;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"Text / Markdown / Scrapbox (*.txt;*.md;*.sb;*.scb)\0*.txt;*.md;*.sb;*.scb\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            LARGE_INTEGER fsz;
            if (GetFileSizeEx(h, &fsz) && fsz.QuadPart > 0 && fsz.QuadPart <= (4LL << 20)) {
                char *raw = (char *)malloc((size_t)fsz.QuadPart + 1);
                DWORD rd = 0;
                if (raw) {
                    ReadFile(h, raw, (DWORD)fsz.QuadPart, &rd, NULL);
                    raw[rd] = '\0';
                    {
                        wchar_t *w = cs_decode_text_auto(raw, (size_t)rd);
                        if (w) {
                            if (g_app.view_mode == VIEW_READ) {
                                g_app.view_mode = VIEW_SPLIT;
                                layout_controls();
                                update_toolbar_labels();
                            }
                            SetFocus(g_app.h_editor);
                            SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)w);
                            apply_wysiwyg_styles();
                            free(w);
                        }
                    }
                    free(raw);
                }
            }
            CloseHandle(h);
        }
    }
}

static void editor_indent_line(int unindent)
{
    DWORD s = 0, e = 0;
    int line, lstart;
    wchar_t *txt;
    SendMessageW(g_app.h_editor, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    line = (int)SendMessageW(g_app.h_editor, EM_LINEFROMCHAR, (WPARAM)s, 0);
    lstart = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)line, 0);
    if (lstart < 0) return;

    if (!unindent) {
        SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)lstart, (LPARAM)lstart);
        SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)L" ");
        SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)(s + 1), (LPARAM)(e + 1));
    } else {
        txt = get_editor_text_alloc();
        if (txt && (txt[lstart] == L' ' || txt[lstart] == L'\t')) {
            SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)lstart, (LPARAM)(lstart + 1));
            SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)L"");
            if (s > (DWORD)lstart) s--;
            if (e > (DWORD)lstart) e--;
            SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)s, (LPARAM)e);
        }
        free(txt);
    }
}

static int is_supported_img_ext(const wchar_t *path)
{
    const wchar_t *ext = wcsrchr(path, L'.');
    if (!ext) return 0;
    return (_wcsicmp(ext, L".png") == 0 || _wcsicmp(ext, L".jpg") == 0 ||
            _wcsicmp(ext, L".jpeg") == 0 || _wcsicmp(ext, L".webp") == 0 ||
            _wcsicmp(ext, L".bmp") == 0 || _wcsicmp(ext, L".gif") == 0);
}

static void insert_image_token_and_show(const wchar_t *rel)
{
    wchar_t ins[MAX_PATH + 12];
    if (g_app.store.default_ext == CS_EXT_MD)
        _snwprintf(ins, MAX_PATH + 11, L"![](%ls)\r\n", rel);
    else
        _snwprintf(ins, MAX_PATH + 11, L"[%ls]\r\n", rel);
    ins[MAX_PATH + 11] = L'\0';
    SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)ins);
    sync_live_preview_from_editor();
    layout_controls();
    InvalidateRect(g_app.hwnd, NULL, FALSE);
}

static int editor_try_paste_image(void)
{
    if (IsClipboardFormatAvailable(CF_BITMAP)) {
        if (OpenClipboard(g_app.hwnd)) {
            HBITMAP hbm = (HBITMAP)GetClipboardData(CF_BITMAP);
            wchar_t rel[MAX_PATH];
            int ok = 0;
            if (hbm && cs_store_save_dib_asset(&g_app.store, hbm, rel, MAX_PATH)) {
                ok = 1;
            }
            CloseClipboard();
            if (ok) {
                insert_image_token_and_show(rel);
                return 1;
            }
        }
    }
    if (IsClipboardFormatAvailable(CF_HDROP)) {
        if (OpenClipboard(g_app.hwnd)) {
            HDROP hd = (HDROP)GetClipboardData(CF_HDROP);
            wchar_t fpath[MAX_PATH * 2] = L"";
            wchar_t rel[MAX_PATH];
            int ok = 0;
            if (hd && DragQueryFileW(hd, 0, fpath, MAX_PATH * 2) > 0 && is_supported_img_ext(fpath)) {
                if (cs_store_copy_asset_file(&g_app.store, fpath, rel, MAX_PATH))
                    ok = 1;
            }
            CloseClipboard();
            if (ok) {
                insert_image_token_and_show(rel);
                return 1;
            }
        }
    }
    return 0;
}

static void do_insert_image_dialog(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"";
    if (g_app.on_home) return;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"Images (*.png;*.jpg;*.jpeg;*.webp;*.gif;*.bmp)\0*.png;*.jpg;*.jpeg;*.webp;*.gif;*.bmp\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        wchar_t rel[MAX_PATH];
        if (cs_store_copy_asset_file(&g_app.store, path, rel, MAX_PATH))
            insert_image_token_and_show(rel);
    }
}

static void editor_jump_link_at_caret(void)
{
    DWORD s = 0, e = 0;
    wchar_t *txt = get_editor_text_alloc();
    wchar_t link[CS_MAX_TITLE];
    if (!txt) return;
    SendMessageW(g_app.h_editor, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    if (cs_extract_link_at(txt, (size_t)s, link, CS_MAX_TITLE)) {
        free(txt);
        open_page_by_title(link, 1);
        return;
    }
    free(txt);
}

static LRESULT CALLBACK editor_sub_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_KEYDOWN:
        if (g_app.ac_open) {
            if (wParam == VK_DOWN || wParam == VK_UP) {
                int cnt = (int)SendMessageW(g_app.h_ac_list, LB_GETCOUNT, 0, 0);
                int sel = (int)SendMessageW(g_app.h_ac_list, LB_GETCURSEL, 0, 0);
                if (cnt > 0) {
                    sel = (wParam == VK_DOWN) ? ((sel + 1) % cnt) : ((sel - 1 + cnt) % cnt);
                    SendMessageW(g_app.h_ac_list, LB_SETCURSEL, (WPARAM)sel, 0);
                }
                return 0;
            }
            if (wParam == VK_RETURN || wParam == VK_TAB) {
                ac_commit();
                return 0;
            }
            if (wParam == VK_ESCAPE) {
                ac_close();
                return 0;
            }
        }
        if (wParam == VK_TAB) {
            int shift = (GetKeyState(VK_SHIFT) & 0x8000) ? 1 : 0;
            editor_indent_line(shift);
            return 0;
        }
        if (wParam == VK_RETURN) {
            /* Cosense-style auto-indent on Enter */
            DWORD s = 0, e = 0;
            int line, lstart, nsp = 0;
            wchar_t *txt = get_editor_text_alloc();
            SendMessageW(hwnd, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
            line = (int)SendMessageW(hwnd, EM_LINEFROMCHAR, (WPARAM)s, 0);
            lstart = (int)SendMessageW(hwnd, EM_LINEINDEX, (WPARAM)line, 0);
            if (txt && lstart >= 0 && line > 0) {
                while ((txt[lstart + nsp] == L' ' || txt[lstart + nsp] == L'\t') && nsp < 32)
                    nsp++;
            }
            free(txt);
            if (nsp > 0) {
                wchar_t ins[40];
                int k;
                ins[0] = L'\r'; ins[1] = L'\n';
                for (k = 0; k < nsp; k++) ins[2 + k] = L' ';
                ins[2 + nsp] = L'\0';
                SendMessageW(hwnd, EM_REPLACESEL, TRUE, (LPARAM)ins);
                return 0;
            }
        }
        if (wParam == VK_F3) {
            editor_jump_link_at_caret();
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'B') {
            if (g_app.store.default_ext == CS_EXT_MD) editor_wrap_selection(L"**", L"**", L"\u592A\u5B57");
            else editor_wrap_selection(L"[* ", L"]", L"\u592A\u5B57");
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'I') {
            editor_wrap_selection(L"[/ ", L"]", L"\u659C\u4F53");
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'L') {
            if (g_app.store.default_ext == CS_EXT_MD) editor_wrap_selection(L"[[", L"]]", L"\u30EA\u30F3\u30AF");
            else editor_wrap_selection(L"[", L"]", L"\u30EA\u30F3\u30AF");
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == '1') {
            if (g_app.store.default_ext == CS_EXT_MD) editor_prefix_current_line(L"# ");
            else editor_wrap_selection(L"[*** ", L"]", L"\u5927\u898B\u51FA\u3057");
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == '2') {
            if (g_app.store.default_ext == CS_EXT_MD) editor_prefix_current_line(L"## ");
            else editor_wrap_selection(L"[** ", L"]", L"\u4E2D\u898B\u51FA\u3057");
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'V') {
            if (editor_try_paste_image())
                return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'E') {
            open_page_in_external_editor(g_app.cur_page);
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'S') {
            flush_current_page();
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000) && wParam == 'F') {
            show_grep_window();
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000) && wParam == 'T') {
            show_howm_window();
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000) && wParam == 'D') {
            do_insert_howm_reminder();
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000) && wParam == 'L') {
            SendMessageW(g_app.hwnd, WM_COMMAND, IDM_VIEW_TREE, 0);
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000) && wParam == 'P') {
            show_pad_window();
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'K') {
            SetFocus(g_app.h_srch);
            SendMessageW(g_app.h_srch, EM_SETSEL, 0, -1);
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'N') {
            create_new_page_prompt();
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            show_home();
            return 0;
        }
        break;

    case WM_LBUTTONUP:
        if (GetKeyState(VK_CONTROL) & 0x8000) {
            LRESULT r = CallWindowProcW(g_app.orig_editor_proc, hwnd, msg, wParam, lParam);
            editor_jump_link_at_caret();
            return r;
        }
        break;

    case WM_KILLFOCUS:
        if ((HWND)wParam != g_app.h_ac_list)
            ac_close();
        break;
    }
    return CallWindowProcW(g_app.orig_editor_proc, hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK srch_sub_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_KEYDOWN) {
        if (wParam == VK_RETURN) {
            wchar_t q[CS_MAX_TITLE];
            GetWindowTextW(hwnd, q, CS_MAX_TITLE);
            if (q[0]) {
                int exact = cs_store_find(&g_app.store, q);
                if (exact >= 0) open_page_by_index(exact, 1);
                else if (g_app.on_home && g_app.query_cnt == 1) open_page_by_index(g_app.query_idx[0], 1);
                else open_page_by_title(q, 1);
            }
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            SetWindowTextW(hwnd, L"");
            if (!g_app.on_home && g_app.view_mode != VIEW_READ)
                SetFocus(g_app.h_editor);
            else
                SetFocus(g_app.hwnd);
            return 0;
        }
    }
    return CallWindowProcW(g_app.orig_srch_proc, hwnd, msg, wParam, lParam);
}

/* -------------------------------------------------------------------------
 * Layout & Painting
 * ------------------------------------------------------------------------- */
static void layout_controls(void)
{
    RECT rc;
    int cw, ch;
    int x = 8, y = 7;
    int left_x = 0, rw;

    GetClientRect(g_app.hwnd, &rc);
    cw = rc.right - rc.left;
    ch = rc.bottom - rc.top;

    MoveWindow(g_app.h_proj,     x, y, 112, 180, TRUE); x += 116;
    MoveWindow(g_app.h_tree_btn, x, y, 28, 22, TRUE);   x += 31;
    MoveWindow(g_app.h_home,     x, y, 28, 22, TRUE);   x += 31;
    MoveWindow(g_app.h_back,     x, y, 26, 22, TRUE);   x += 28;
    MoveWindow(g_app.h_fwd,      x, y, 26, 22, TRUE);   x += 30;
    MoveWindow(g_app.h_new,      x, y, 28, 22, TRUE);   x += 31;
    MoveWindow(g_app.h_grep,     x, y, 28, 22, TRUE);   x += 31;
    MoveWindow(g_app.h_filer,    x, y, 28, 22, TRUE);   x += 31;
    MoveWindow(g_app.h_howm,     x, y, 28, 22, TRUE);   x += 31;
    MoveWindow(g_app.h_clip_btn, x, y, 28, 22, TRUE);   x += 31;
    MoveWindow(g_app.h_pad_btn,  x, y, 28, 22, TRUE);   x += 34;

    {
        int right_w = 98 + 31 + 31 + 31 + 12;
        int srch_w = cw - x - right_w;
        if (srch_w < 90) srch_w = 90;
        MoveWindow(g_app.h_srch, x, y, srch_w, 22, TRUE);
        x += srch_w + 6;
    }

    MoveWindow(g_app.h_sort,  x, y, 94, 120, TRUE); x += 98;
    MoveWindow(g_app.h_view,  x, y, 28, 22, TRUE); x += 31;
    MoveWindow(g_app.h_pin,   x, y, 28, 22, TRUE); x += 31;
    MoveWindow(g_app.h_theme, x, y, 28, 22, TRUE);

    MoveWindow(g_app.h_status, 0, ch - STATUSBAR_H, cw, STATUSBAR_H, TRUE);
    ch -= STATUSBAR_H;

    if (g_app.show_tree && g_app.h_tree && cw > 420) {
        int tw = g_app.tree_w;
        if (tw < 140) tw = 140;
        if (tw > cw / 2) tw = cw / 2;
        ShowWindow(g_app.h_tree, SW_SHOW);
        MoveWindow(g_app.h_tree, 0, TOOLBAR_H, tw, ch - TOOLBAR_H, TRUE);
        left_x = tw + 1;
    } else if (g_app.h_tree) {
        ShowWindow(g_app.h_tree, SW_HIDE);
    }
    rw = cw - left_x;
    if (rw < 80) rw = 80;

    if (g_app.on_home) {
        int i;
        ShowWindow(g_app.h_editor, SW_HIDE);
        for (i = 0; i < FMT_BTN_COUNT; i++)
            ShowWindow(g_app.h_fmt[i], SW_HIDE);
        SetRect(&g_app.rc_grid, left_x, TOOLBAR_H, cw, ch);
        SetRectEmpty(&g_app.rc_preview);
        SetRectEmpty(&g_app.rc_imgstrip);
        SetRectEmpty(&g_app.rc_hops);
    } else {
        int i, fx = left_x + 8;
        int top_y = TOOLBAR_H + FMTBAR_H;
        int hops_h = (ch > 380) ? HOPS_PANEL_H : (ch / 3);
        int body_h = ch - top_y - hops_h;
        static const int fwidths[FMT_BTN_COUNT] = { 56, 30, 30, 26, 26, 26, 26, 30, 34, 26, 44, 48, 42, 44, 68 };
        for (i = 0; i < FMT_BTN_COUNT; i++) {
            ShowWindow(g_app.h_fmt[i], SW_SHOW);
            MoveWindow(g_app.h_fmt[i], fx, TOOLBAR_H + 4, fwidths[i], 22, TRUE);
            fx += fwidths[i] + 3;
        }
        if (body_h < 80) body_h = 80;
        SetRectEmpty(&g_app.rc_grid);
        SetRectEmpty(&g_app.rc_imgstrip);
        SetRect(&g_app.rc_hops, left_x, top_y + body_h, cw, ch);

        if (g_app.view_mode == VIEW_EDIT) {
            int img_cnt = cs_count_page_images(&g_app.store, g_app.live_text);
            int strip_h = (img_cnt > 0 && body_h > 220) ? 136 : 0;
            ShowWindow(g_app.h_editor, SW_SHOW);
            MoveWindow(g_app.h_editor, left_x, top_y, rw, body_h - strip_h, TRUE);
            if (strip_h > 0)
                SetRect(&g_app.rc_imgstrip, left_x, top_y + body_h - strip_h, cw, top_y + body_h);
            SetRectEmpty(&g_app.rc_preview);
        } else if (g_app.view_mode == VIEW_READ) {
            ShowWindow(g_app.h_editor, SW_HIDE);
            SetRect(&g_app.rc_preview, left_x, top_y, cw, top_y + body_h);
        } else {
            int half = rw / 2;
            ShowWindow(g_app.h_editor, SW_SHOW);
            MoveWindow(g_app.h_editor, left_x, top_y, half, body_h, TRUE);
            SetRect(&g_app.rc_preview, left_x + half + 1, top_y, cw, top_y + body_h);
        }
    }
}

static void paint_main(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc;
    int cw, ch;
    HDC hMem;
    HBITMAP hBm;
    HGDIOBJ oldBm;

    GetClientRect(hwnd, &rc);
    cw = rc.right - rc.left;
    ch = rc.bottom - rc.top;
    if (cw <= 0 || ch <= 0) {
        EndPaint(hwnd, &ps);
        return;
    }

    hMem = CreateCompatibleDC(hdc);
    hBm = CreateCompatibleBitmap(hdc, cw, ch);
    oldBm = SelectObject(hMem, hBm);

    /* Toolbar + WYSIWYG Format Bar background */
    {
        int bar_h = g_app.on_home ? TOOLBAR_H : (TOOLBAR_H + FMTBAR_H);
        RECT tb = { 0, 0, cw, bar_h };
        HPEN pen = CreatePen(PS_SOLID, 1, g_app.rctx.th.border);
        HGDIOBJ op;
        FillRect(hMem, &tb, g_app.hbr_bar_bg);
        op = SelectObject(hMem, pen);
        MoveToEx(hMem, 0, TOOLBAR_H - 1, NULL);
        LineTo(hMem, cw, TOOLBAR_H - 1);
        if (!g_app.on_home) {
            MoveToEx(hMem, 0, bar_h - 1, NULL);
            LineTo(hMem, cw, bar_h - 1);
        }
        if (g_app.show_tree && cw > 420) {
            int tw = g_app.tree_w;
            if (tw < 140) tw = 140;
            if (tw > cw / 2) tw = cw / 2;
            MoveToEx(hMem, tw, TOOLBAR_H, NULL);
            LineTo(hMem, tw, ch - STATUSBAR_H);
        }
        SelectObject(hMem, op);
        DeleteObject(pen);
    }

    if (g_app.on_home) {
        int sav = SaveDC(hMem);
        IntersectClipRect(hMem, g_app.rc_grid.left, g_app.rc_grid.top, g_app.rc_grid.right, g_app.rc_grid.bottom);
        g_app.grid_content_h = cs_render_card_grid(
            hMem, &g_app.rctx, &g_app.store,
            g_app.query_idx, g_app.query_cnt,
            &g_app.rc_grid, g_app.grid_scroll, g_app.grid_hover_page, &g_app.grid_hits);
        RestoreDC(hMem, sav);
    } else {
        if (!IsRectEmpty(&g_app.rc_preview)) {
            int sav = SaveDC(hMem);
            if (g_app.view_mode == VIEW_SPLIT) {
                HPEN pen = CreatePen(PS_SOLID, 1, g_app.rctx.th.border);
                HGDIOBJ op = SelectObject(hMem, pen);
                MoveToEx(hMem, g_app.rc_preview.left - 1, g_app.rc_preview.top, NULL);
                LineTo(hMem, g_app.rc_preview.left - 1, g_app.rc_preview.bottom);
                SelectObject(hMem, op);
                DeleteObject(pen);
            }
            IntersectClipRect(hMem, g_app.rc_preview.left, g_app.rc_preview.top,
                              g_app.rc_preview.right, g_app.rc_preview.bottom);
            g_app.prev_content_h = cs_render_preview(
                hMem, &g_app.rctx, &g_app.store,
                g_app.live_text ? g_app.live_text : L"",
                &g_app.rc_preview, g_app.prev_scroll, &g_app.prev_hits);
            RestoreDC(hMem, sav);
        }
        if (!IsRectEmpty(&g_app.rc_imgstrip)) {
            int sav = SaveDC(hMem);
            IntersectClipRect(hMem, g_app.rc_imgstrip.left, g_app.rc_imgstrip.top,
                              g_app.rc_imgstrip.right, g_app.rc_imgstrip.bottom);
            cs_render_page_images(hMem, &g_app.rctx, &g_app.store,
                                  g_app.live_text ? g_app.live_text : L"",
                                  &g_app.rc_imgstrip, &g_app.imgstrip_hits);
            RestoreDC(hMem, sav);
        }
        if (!IsRectEmpty(&g_app.rc_hops)) {
            int sav = SaveDC(hMem);
            IntersectClipRect(hMem, g_app.rc_hops.left, g_app.rc_hops.top,
                              g_app.rc_hops.right, g_app.rc_hops.bottom);
            g_app.hops_content_h = cs_render_hops(
                hMem, &g_app.rctx, &g_app.store,
                &g_app.hops, &g_app.rc_hops, g_app.hops_scroll,
                g_app.hops_hover_hit, &g_app.hops_hits);
            RestoreDC(hMem, sav);
        }
    }

    BitBlt(hdc, 0, 0, cw, ch, hMem, 0, 0, SRCCOPY);
    SelectObject(hMem, oldBm);
    DeleteObject(hBm);
    DeleteDC(hMem);
    EndPaint(hwnd, &ps);
}

/* -------------------------------------------------------------------------
 * JSON Import / Export dialogs
 * ------------------------------------------------------------------------- */
static void do_import_json(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"";
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"Cosense JSON (*.json)\0*.json\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        int cnt = 0;
        int conv_md = (MessageBoxW(g_app.hwnd,
            L"Cosense \u8A18\u6CD5\u3092 Markdown \u8A18\u6CD5\u306B\u5909\u63DB\u3057\u3066\u53D6\u308A\u8FBC\u307F\u307E\u3059\u304B\uFF1F\n\u30FB\u306F\u3044: Markdown \u3078\u5909\u63DB\uFF08Obsidian \u7B49\u3068\u4E92\u63DB\uFF09\n\u30FB\u3044\u3044\u3048: Cosense \u8A18\u6CD5\u306E\u307E\u307E\u53D6\u308A\u8FBC\u3080",
            APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) ? 1 : 0;
        flush_current_page();
        if (cs_store_import_cosense_json(&g_app.store, path, &cnt, conv_md)) {
            wchar_t msg[128];
            db_cache_sync_store(&g_app.db, &g_app.store);
            _snwprintf(msg, 127, L"%d \u30DA\u30FC\u30B8\u3092\u8AAD\u307F\u8FBC\u307F\u307E\u3057\u305F\u3002", cnt);
            msg[127] = L'\0';
            MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
            show_home();
        } else {
            MessageBoxW(g_app.hwnd, L"JSON \u306E\u8AAD\u307F\u8FBC\u307F\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        }
    }
}

static void do_export_json(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"hopnote-export.json";
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"Cosense JSON (*.json)\0*.json\0";
    ofn.lpstrDefExt = L"json";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&ofn)) {
        int conv_cs = (MessageBoxW(g_app.hwnd,
            L"Markdown \u8A18\u6CD5\u3092 Cosense \u8A18\u6CD5\u3078\u5909\u63DB\u3057\u3066\u66F8\u304D\u51FA\u3057\u307E\u3059\u304B\uFF1F\n\u30FB\u306F\u3044: \u672C\u5BB6 Cosense \u7528\u306B\u5909\u63DB\n\u30FB\u3044\u3044\u3048: \u5143\u306E\u8A18\u6CD5\u306E\u307E\u307E\u66F8\u304D\u51FA\u3059",
            APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) ? 1 : 0;
        flush_current_page();
        if (cs_store_export_cosense_json(&g_app.store, path, conv_cs)) {
            MessageBoxW(g_app.hwnd, L"Cosense \u5F62\u5F0F JSON \u3092\u66F8\u304D\u51FA\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(g_app.hwnd, L"JSON \u306E\u66F8\u304D\u51FA\u3057\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        }
    }
}

static void do_convert_current_page(int to_md)
{
    wchar_t *old_b, *conv;
    if (g_app.on_home || g_app.cur_page < 0 || g_app.cur_page >= g_app.store.count)
        return;
    flush_current_page();
    old_b = g_app.store.pages[g_app.cur_page].body
          ? _wcsdup(g_app.store.pages[g_app.cur_page].body) : NULL;
    if (!old_b) return;
    conv = to_md ? cs_convert_cosense_to_md(old_b) : cs_convert_md_to_cosense(old_b);
    if (conv) {
        cs_store_save_page(&g_app.store, g_app.cur_page, conv);
        db_cache_record_save(&g_app.db, &g_app.store.pages[g_app.cur_page], old_b);
        free(conv);
        open_page_by_index(g_app.cur_page, 0);
    }
    free(old_b);
}

static void do_export_html(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"hopnote-portable.html";
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"HTML File (*.html)\0*.html\0";
    ofn.lpstrDefExt = L"html";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&ofn)) {
        flush_current_page();
        if (cs_store_export_html(&g_app.store, path)) {
            MessageBoxW(g_app.hwnd,
                        L"Android/\u30D6\u30E9\u30A6\u30B6\u7528 HTML \u3092\u66F8\u304D\u51FA\u3057\u307E\u3057\u305F\u3002\n\u30B9\u30DE\u30DB\u5074\u3067\u7DE8\u96C6\u3057\u305F\u5185\u5BB9\u306F\u300CJSON\u66F8\u51FA(PC\u53D6\u8FBC\u7528)\u300D\u304B\u3089\u53D6\u308A\u623B\u305B\u307E\u3059\u3002",
                        APP_TITLE, MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(g_app.hwnd, L"HTML \u306E\u66F8\u304D\u51FA\u3057\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        }
    }
}

static void do_import_text(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"";
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"Markdown / Scrapbox / Text (*.md;*.sb;*.scb;*.txt)\0*.md;*.sb;*.scb;*.txt\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        int idx;
        flush_current_page();
        idx = cs_store_import_text_file(&g_app.store, path);
        if (idx >= 0) open_page_by_index(idx, 1);
    }
}

static void do_import_obsidian_vault(const wchar_t *preset_dir)
{
    wchar_t dir[MAX_PATH * 2];
    int pages = 0, assets = 0;

    if (preset_dir && preset_dir[0]) {
        wcsncpy(dir, preset_dir, MAX_PATH * 2 - 1);
        dir[MAX_PATH * 2 - 1] = L'\0';
    } else {
        BROWSEINFOW bi;
        PIDLIST_ABSOLUTE pidl;
        memset(&bi, 0, sizeof(bi));
        bi.hwndOwner = g_app.hwnd;
        bi.lpszTitle = L"Obsidian Vault \u30D5\u30A9\u30EB\u30C0\u3092\u9078\u629E";
        bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        pidl = SHBrowseForFolderW(&bi);
        if (!pidl) return;
        if (!SHGetPathFromIDListW(pidl, dir)) {
            CoTaskMemFree(pidl);
            return;
        }
        CoTaskMemFree(pidl);
    }

    flush_current_page();
    SetCursor(LoadCursorW(NULL, IDC_WAIT));
    if (cs_store_import_obsidian_vault(&g_app.store, dir, &pages, &assets)) {
        wchar_t msg[256];
        db_cache_sync_store(&g_app.db, &g_app.store);
        show_home();
        _snwprintf(msg, 255,
                   L"Obsidian Vault \u304B\u3089 %d \u30DA\u30FC\u30B8\uFF08\u753B\u50CF %d \u4EF6\uFF09\u3092\u30A4\u30F3\u30DD\u30FC\u30C8\u3057\u307E\u3057\u305F\u3002",
                   pages, assets);
        msg[255] = L'\0';
        MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBoxW(g_app.hwnd,
                    L"\u6307\u5B9A\u3055\u308C\u305F\u30D5\u30A9\u30EB\u30C0\u306B .md \u30D5\u30A1\u30A4\u30EB\u304C\u898B\u3064\u304B\u308A\u307E\u305B\u3093\u3067\u3057\u305F\u3002",
                    APP_TITLE, MB_OK | MB_ICONWARNING);
    }
}

static void seed_welcome_notes_if_empty(void)
{
    if (g_app.store.count > 0) return;
    cs_store_create_or_open(&g_app.store, L"\u306F\u3058\u3081\u306B",
        L"[** HopNote \u3078\u3088\u3046\u3053\u305D]\r\n"
        L" Win32 \u30CD\u30A4\u30C6\u30A3\u30D6\u3067\u52D5\u304F\u8EFD\u91CF\u30ED\u30FC\u30AB\u30EB\u30E1\u30E2\u74B0\u5883\u3067\u3059\u3002\r\n"
        L" 1\u30DA\u30FC\u30B8 = 1\u30C6\u30AD\u30B9\u30C8\u30D5\u30A1\u30A4\u30EB\uFF08UTF-8\uFF09\u3067 notes/ \u30D5\u30A9\u30EB\u30C0\u306B\u4FDD\u5B58\u3055\u308C\u307E\u3059\u3002\r\n"
        L" [Cosense\u8A18\u6CD5] \u3084 [2\u30DB\u30C3\u30D7\u30EA\u30F3\u30AF] \u3092\u30AF\u30EA\u30C3\u30AF\u3059\u308B\u3068\u79FB\u52D5\u3067\u304D\u307E\u3059\u3002\r\n"
        L" \u7DE8\u96C6\u4E2D\u306F Ctrl+\u30AF\u30EA\u30C3\u30AF \u307E\u305F\u306F F3 \u3067\u30EA\u30F3\u30AF\u5148\u3078\u79FB\u52D5\u3067\u304D\u307E\u3059\u3002\r\n"
        L"\r\n"
        L"#\u30AC\u30A4\u30C9 #HopNote");
    cs_store_create_or_open(&g_app.store, L"Cosense\u8A18\u6CD5",
        L"[* \u3088\u304F\u4F7F\u3046\u8A18\u6CD5]\r\n"
        L" \u884C\u982D\u306E\u30B9\u30DA\u30FC\u30B9\u30FBTab \u3067\u7B87\u6761\u66F8\u304D\uFF08Tab / Shift+Tab \u3067\u6BB5\u4E0B\u3052\u30FB\u6BB5\u4E0A\u3052\uFF09\r\n"
        L" [*** \u5927\u898B\u51FA\u3057] / [** \u4E2D\u898B\u51FA\u3057] / [* \u592A\u5B57] / [/ \u659C\u4F53] / [- \u6253\u6D88]\r\n"
        L" [ \u3092\u5165\u529B\u3059\u308B\u3068\u65E2\u5B58\u30DA\u30FC\u30B8\u306E\u88DC\u5B8C\u304C\u51FA\u307E\u3059\u3002\r\n"
        L" \u753B\u50CF\u306F Ctrl+V \u8CBC\u308A\u4ED8\u3051\u3001\u307E\u305F\u306F\u30C9\u30E9\u30C3\u30B0\uFF06\u30C9\u30ED\u30C3\u30D7\u3067 _assets/ \u306B\u4FDD\u5B58\u3055\u308C\u307E\u3059\u3002\r\n"
        L"> \u5F15\u7528\u30D6\u30ED\u30C3\u30AF\u3082 > \u3067\u66F8\u3051\u307E\u3059\u3002\r\n"
        L"code:example.txt\r\n"
        L"  code:\u30D5\u30A1\u30A4\u30EB\u540D \u306E\u6B21\u306E\u884C\u3092\u5B57\u4E0B\u3052\u3059\u308B\u3068\u30B3\u30FC\u30C9\u30D6\u30ED\u30C3\u30AF\u306B\u306A\u308A\u307E\u3059\u3002\r\n"
        L"\r\n"
        L"#\u30AC\u30A4\u30C9");
    cs_store_create_or_open(&g_app.store, L"2\u30DB\u30C3\u30D7\u30EA\u30F3\u30AF",
        L" \u540C\u3058 [\u30EA\u30F3\u30AF] \u3084 #\u30BF\u30B0 \u3092\u5171\u6709\u3059\u308B\u30DA\u30FC\u30B8\u304C\u4E0B\u90E8\u306B\u81EA\u52D5\u8868\u793A\u3055\u308C\u307E\u3059\u3002\r\n"
        L" \u305F\u3068\u3048\u3070\u3053\u306E\u30DA\u30FC\u30B8\u306F #\u30AC\u30A4\u30C9 \u3092\u6301\u3063\u3066\u3044\u308B\u305F\u3081\u3001[\u306F\u3058\u3081\u306B] \u3068 [Cosense\u8A18\u6CD5] \u304C 2-hop \u3067\u7E4B\u304C\u308A\u307E\u3059\u3002\r\n"
        L"\r\n"
        L"#\u30AC\u30A4\u30C9 #HopNote");
    cs_store_toggle_pin(&g_app.store, 0);
}

/* -------------------------------------------------------------------------
 * Main Window Procedure
 * ------------------------------------------------------------------------- */
static HMENU create_main_menubar(void)
{
    HMENU hBar  = CreateMenu();
    HMENU hFile = CreatePopupMenu();
    HMENU hEdit = CreatePopupMenu();
    HMENU hView = CreatePopupMenu();
    HMENU hProj = CreatePopupMenu();
    HMENU hSet  = CreatePopupMenu();
    HMENU hExt  = CreatePopupMenu();
    HMENU hHelp = CreatePopupMenu();

    AppendMenuW(hFile, MF_STRING, IDM_NEW_PAGE,    L"\u65B0\u898F\u30DA\u30FC\u30B8(&N)\tCtrl+N");
    AppendMenuW(hFile, MF_STRING, IDM_CLIP_SCRAP,  L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u304B\u3089\u65B0\u898F\u30E1\u30E2(&C)\tCtrl+Alt+V");
    AppendMenuW(hFile, MF_STRING, IDM_CLIP_WATCH,  L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u81EA\u52D5\u76E3\u8996 (Ctrl+C \u3067\u81EA\u52D5\u53D6\u8FBC)");
    AppendMenuW(hFile, MF_STRING, IDM_OPEN_EXT_ED, L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F(&E)\tCtrl+E");
    AppendMenuW(hFile, MF_STRING, IDM_DELETE_PAGE, L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u524A\u9664(&D)");
    AppendMenuW(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hFile, MF_STRING, IDM_EXPORT_HTML, L"HTML \u66F8\u304D\u51FA\u3057 (Android/\u30D6\u30E9\u30A6\u30B6\u7528)(&H)...");
    AppendMenuW(hFile, MF_STRING, IDM_IMPORT_JSON, L"Cosense JSON \u3092\u8AAD\u307F\u8FBC\u3080(&I)...");
    AppendMenuW(hFile, MF_STRING, IDM_EXPORT_JSON, L"Cosense JSON \u3092\u66F8\u304D\u51FA\u3059(&E)...");
    AppendMenuW(hFile, MF_STRING, IDM_IMPORT_OBSIDIAN, L"Obsidian Vault \u30D5\u30A9\u30EB\u30C0\u3092\u8AAD\u307F\u8FBC\u3080(&V)...");
    AppendMenuW(hFile, MF_STRING, IDM_IMPORT_TEXT, L"Markdown / .sb / \u30C6\u30AD\u30B9\u30C8\u3092\u65B0\u898F\u30DA\u30FC\u30B8\u3068\u3057\u3066\u53D6\u308A\u8FBC\u3080(&T)...");
    AppendMenuW(hFile, MF_STRING, IDM_INSERT_TEXT, L"\u73FE\u5728\u306E\u30DA\u30FC\u30B8\u672C\u6587\u3078\u30C6\u30AD\u30B9\u30C8\u3092\u633F\u5165(&M)...");
    AppendMenuW(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hFile, MF_STRING, IDM_OPEN_FILER,  L"\u30D5\u30A1\u30A4\u30E9\u30FC\u3067\u30ED\u30FC\u30AB\u30EB\u3092\u958B\u304F(&L)\tCtrl+Shift+O");
    AppendMenuW(hFile, MF_STRING, IDM_OPEN_FOLDER, L"notes \u30D5\u30A9\u30EB\u30C0\u3092\u958B\u304F(&O)");
    AppendMenuW(hFile, MF_STRING, IDM_RELOAD,      L"\u518D\u8AAD\u8FBC(&R)\tF5");
    AppendMenuW(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hFile, MF_STRING, IDM_EXIT,        L"\u7D42\u4E86(&X)\tAlt+F4");

    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_UNDO,   L"\u5143\u306B\u623B\u3059(&U)\tCtrl+Z");
    AppendMenuW(hEdit, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_CUT,    L"\u5207\u308A\u53D6\u308A(&T)\tCtrl+X");
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_COPY,   L"\u30B3\u30D4\u30FC(&C)\tCtrl+C");
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_PASTE,  L"\u8CBC\u308A\u4ED8\u3051 / \u753B\u50CF\u8CBC\u4ED8(&P)\tCtrl+V");
    AppendMenuW(hEdit, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hEdit, MF_STRING, IDM_INSERT_IMG,  L"\u753B\u50CF\u30D5\u30A1\u30A4\u30EB\u3092\u633F\u5165(&G)...");
    AppendMenuW(hEdit, MF_STRING, IDM_INSERT_HOWM, L"howm \u30EA\u30DE\u30A4\u30F3\u30C0\u633F\u5165 ([\u4ECA\u65E5]+ )(&D)\tCtrl+Shift+D");
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_INDENT, L"\u6BB5\u4E0B\u3052\tTab");
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_UNIND,  L"\u6BB5\u4E0A\u3052\tShift+Tab");
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_JUMP,   L"\u30EA\u30F3\u30AF\u5148\u3078\u79FB\u52D5(&J)\tF3");
    AppendMenuW(hEdit, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_GREP,   L"\u5168\u6587 Grep \u691C\u7D22(&F)...\tCtrl+Shift+F");
    AppendMenuW(hEdit, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hEdit, MF_STRING, IDM_CONV_TO_MD,  L"\u3053\u306E\u30DA\u30FC\u30B8\u3092 Markdown \u8A18\u6CD5\u3078\u5909\u63DB");
    AppendMenuW(hEdit, MF_STRING, IDM_CONV_TO_CS,  L"\u3053\u306E\u30DA\u30FC\u30B8\u3092 Cosense \u8A18\u6CD5\u3078\u5909\u63DB");

    AppendMenuW(hView, MF_STRING, IDM_VIEW_HOME,   L"\u30DB\u30FC\u30E0 (\u30AB\u30FC\u30C9\u4E00\u89A7)(&H)\tEsc");
    AppendMenuW(hView, MF_STRING, IDM_VIEW_TREE,   L"\u30C4\u30EA\u30FC\u30DA\u30A4\u30F3\u3092\u8868\u793A(&L)\tCtrl+Shift+L");
    AppendMenuW(hView, MF_STRING, IDM_VIEW_HOWM,   L"\u4E88\u5B9A\u30FBTODO (howm \u30EA\u30DE\u30A4\u30F3\u30C0)(&T)...\tCtrl+Shift+T");
    AppendMenuW(hView, MF_STRING, IDM_VIEW_PAD,    L"\u7D19\u675F\u4ED8\u7B8B (\u30D1\u30E9\u30D1\u30E9\u30E1\u30E2)(&P)...\tCtrl+Shift+P");
    AppendMenuW(hView, MF_STRING, IDM_VIEW_BACK,   L"\u623B\u308B(&B)\tAlt+\u2190");
    AppendMenuW(hView, MF_STRING, IDM_VIEW_FWD,    L"\u9032\u3080(&F)\tAlt+\u2192");
    AppendMenuW(hView, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hView, MF_STRING, IDM_VIEW_EDIT,   L"1\u30DA\u30A4\u30F3 WYSIWYG (\u65E2\u5B9A)");
    AppendMenuW(hView, MF_STRING, IDM_VIEW_READ,   L"\u95B2\u89A7\u306E\u307F");
    AppendMenuW(hView, MF_STRING, IDM_VIEW_SPLIT,  L"2\u30DA\u30A4\u30F3\u5206\u5272 (\u7DE8\u96C6\uFF0B\u30D7\u30EC\u30D3\u30E5\u30FC)");
    AppendMenuW(hView, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hView, MF_STRING, IDM_VIEW_PIN,    L"\u30D4\u30F3\u7559\u3081(&P)");
    AppendMenuW(hView, MF_STRING, IDM_VIEW_DARK,   L"\u30C0\u30FC\u30AF\u30C6\u30FC\u30DE(&D)");

    AppendMenuW(hProj, MF_STRING, IDM_PROJ_NEW,    L"\u65B0\u898F\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u4F5C\u6210(&N)...");
    AppendMenuW(hProj, MF_STRING, IDM_PROJ_ADD,    L"\u65E2\u5B58\u30D5\u30A9\u30EB\u30C0\u3092\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3068\u3057\u3066\u8FFD\u52A0(&A)...");
    AppendMenuW(hProj, MF_STRING, IDM_PROJ_REMOVE, L"\u73FE\u5728\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u30EA\u30B9\u30C8\u304B\u3089\u5916\u3059(&R)");
    AppendMenuW(hProj, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hProj, MF_STRING, IDM_DB_RESTORE_REV, L"\u5C65\u6B74\u30FB\u524A\u9664\u6E08\u307F\u30DA\u30FC\u30B8\u304B\u3089\u5FA9\u5143 (DB)(&H)...");
    AppendMenuW(hProj, MF_STRING, IDM_DB_RESTORE_ALL, L"DB \u304B\u3089\u5168\u30DA\u30FC\u30B8\u3092\u30D5\u30A9\u30EB\u30C0\u3078\u4E00\u62EC\u5FA9\u5143(&E)...");
    AppendMenuW(hProj, MF_STRING, IDM_DB_BACKUP,      L"DB \u30D0\u30C3\u30AF\u30A2\u30C3\u30D7\u30D5\u30A1\u30A4\u30EB\u3092\u4FDD\u5B58(&B)...");
    AppendMenuW(hProj, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hProj, MF_STRING, IDM_OPEN_FOLDER, L"\u73FE\u5728\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u30D5\u30A9\u30EB\u30C0\u3092\u958B\u304F(&O)");

    AppendMenuW(hExt,  MF_STRING, IDM_EXT_MD,      L".md (Markdown)");
    AppendMenuW(hExt,  MF_STRING, IDM_EXT_SB,      L".sb (Scrapbox / Cosense)");
    AppendMenuW(hExt,  MF_STRING, IDM_EXT_TXT,     L".txt (\u30C6\u30AD\u30B9\u30C8)");
    AppendMenuW(hSet,  MF_POPUP,  (UINT_PTR)hExt,  L"\u65B0\u898F\u30DA\u30FC\u30B8\u306E\u4FDD\u5B58\u5F62\u5F0F(&E)");
    AppendMenuW(hSet,  MF_SEPARATOR, 0, NULL);
    AppendMenuW(hSet,  MF_STRING, IDM_SET_EXT_ED,  L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3092\u6307\u5B9A...");
    AppendMenuW(hSet,  MF_STRING, IDM_CLR_EXT_ED,  L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u6307\u5B9A\u3092\u30AF\u30EA\u30A2 (\u65E2\u5B9A\u30A2\u30D7\u30EA)");
    AppendMenuW(hSet,  MF_SEPARATOR, 0, NULL);
    AppendMenuW(hSet,  MF_STRING, IDM_SET_EXT_FILER, L"\u5916\u90E8\u30D5\u30A1\u30A4\u30E9\u30FC\u3092\u6307\u5B9A...");
    AppendMenuW(hSet,  MF_STRING, IDM_CLR_EXT_FILER, L"\u5916\u90E8\u30D5\u30A1\u30A4\u30E9\u30FC\u6307\u5B9A\u3092\u30AF\u30EA\u30A2 (Explorer)");
    AppendMenuW(hSet,  MF_SEPARATOR, 0, NULL);
    AppendMenuW(hSet,  MF_STRING, IDM_SET_SUSIE_DIR, L"Susie \u30D7\u30E9\u30B0\u30A4\u30F3\u30D5\u30A9\u30EB\u30C0\u3092\u6307\u5B9A (*.sph)...");
    AppendMenuW(hSet,  MF_STRING, IDM_CLR_SUSIE_DIR, L"Susie \u30D7\u30E9\u30B0\u30A4\u30F3\u30D5\u30A9\u30EB\u30C0\u6307\u5B9A\u3092\u30AF\u30EA\u30A2");
    AppendMenuW(hSet,  MF_STRING, IDM_SET_DLL_DIR,   L"\u5916\u90E8 DLL \u30D5\u30A9\u30EB\u30C0\u3092\u6307\u5B9A (onigmo / bregonig / migemo)...");
    AppendMenuW(hSet,  MF_STRING, IDM_CLR_DLL_DIR,   L"\u5916\u90E8 DLL \u30D5\u30A9\u30EB\u30C0\u6307\u5B9A\u3092\u30AF\u30EA\u30A2");
    AppendMenuW(hSet,  MF_SEPARATOR, 0, NULL);
    AppendMenuW(hSet,  MF_STRING, IDM_TRAY_MIN,      L"\u00D7\u30DC\u30BF\u30F3\u3067\u30BF\u30B9\u30AF\u30C8\u30EC\u30A4\u306B\u683C\u7D0D");
    AppendMenuW(hSet,  MF_STRING, IDM_EXT_STATUS,    L"\u62E1\u5F35\u30D7\u30E9\u30B0\u30A4\u30F3\u30FBDLL \u8AAD\u8FBC\u72B6\u614B\u3092\u78BA\u8A8D...");

    AppendMenuW(hHelp, MF_STRING, IDM_HELP_KEYS,   L"\u30AD\u30FC\u64CD\u4F5C\u30FB\u8A18\u6CD5\u30D8\u30EB\u30D7(&K)");

    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hFile, L"\u30D5\u30A1\u30A4\u30EB(&F)");
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hEdit, L"\u7DE8\u96C6(&E)");
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hView, L"\u8868\u793A(&V)");
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hProj, L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8(&P)");
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hSet,  L"\u8A2D\u5B9A(&S)");
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hHelp, L"\u30D8\u30EB\u30D7(&H)");
    return hBar;
}

static LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE: {
        HINSTANCE hi = GetModuleHandleW(NULL);
        g_app.hfont_ui = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Meiryo UI");
        g_app.hfont_edit = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Meiryo UI");

        g_app.h_menubar = create_main_menubar();
        SetMenu(hwnd, g_app.h_menubar);

        g_app.h_proj     = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_CMB_PROJ, hi, NULL);
        g_app.h_tree_btn = CreateWindowW(L"BUTTON", L"Tree", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_TREE, hi, NULL);
        g_app.h_home     = CreateWindowW(L"BUTTON", L"\u30DB\u30FC\u30E0", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_HOME, hi, NULL);
        g_app.h_back  = CreateWindowW(L"BUTTON", L"\u25C0", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_BACK, hi, NULL);
        g_app.h_fwd   = CreateWindowW(L"BUTTON", L"\u25B6", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_FWD, hi, NULL);
        g_app.h_new   = CreateWindowW(L"BUTTON", L"+", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_NEW, hi, NULL);
        g_app.h_grep  = CreateWindowW(L"BUTTON", L"Grep", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_GREP, hi, NULL);
        g_app.h_filer = CreateWindowW(L"BUTTON", L"Filer", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_FILER, hi, NULL);
        g_app.h_howm     = CreateWindowW(L"BUTTON", L"TODO", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_HOWM, hi, NULL);
        g_app.h_clip_btn = CreateWindowW(L"BUTTON", L"Clip", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_CLIP, hi, NULL);
        g_app.h_pad_btn  = CreateWindowW(L"BUTTON", L"Pad",  WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_PAD,  hi, NULL);
        g_app.h_srch  = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_EDIT_SRCH, hi, NULL);
        g_app.h_sort  = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_CMB_SORT, hi, NULL);
        g_app.h_view  = CreateWindowW(L"BUTTON", L"\u5206\u5272", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_VIEW, hi, NULL);
        g_app.h_pin   = CreateWindowW(L"BUTTON", L"\u2606", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_PIN, hi, NULL);
        g_app.h_theme = CreateWindowW(L"BUTTON", L"\u6697", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_THEME, hi, NULL);
        g_app.h_status = CreateWindowExW(0, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, hwnd, (HMENU)IDC_STATUS, hi, NULL);

        /* Load Win32 RichEdit (msftedit.dll -> riched20.dll -> fallback EDIT) */
        {
            const wchar_t *ed_cls = L"EDIT";
            g_app.h_riched_dll = LoadLibraryExW(L"msftedit.dll", NULL, 0x00000800u);
            if (g_app.h_riched_dll) {
                ed_cls = L"RICHEDIT50W";
                g_app.is_richedit = 1;
            } else {
                g_app.h_riched_dll = LoadLibraryExW(L"riched20.dll", NULL, 0x00000800u);
                if (g_app.h_riched_dll) {
                    ed_cls = L"RichEdit20W";
                    g_app.is_richedit = 1;
                }
            }
            g_app.h_editor = CreateWindowExW(0, ed_cls, L"",
                                             WS_CHILD | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                                             0, 0, 0, 0, hwnd, (HMENU)IDC_EDITOR, hi, NULL);
            if (g_app.is_richedit) {
                SendMessageW(g_app.h_editor, EM_EXLIMITTEXT, 0, 2 * 1024 * 1024);
                SendMessageW(g_app.h_editor, EM_SETEVENTMASK, 0, ENM_CHANGE);
                SendMessageW(g_app.h_editor, EM_SETBKGNDCOLOR, 0, (LPARAM)g_app.rctx.th.card_bg);
            } else {
                SendMessageW(g_app.h_editor, EM_SETLIMITTEXT, 2 * 1024 * 1024, 0);
                SendMessageW(g_app.h_editor, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(12, 12));
            }
        }

        /* WYSIWYG formatting toolbar buttons */
        {
            static const wchar_t *flbls[FMT_BTN_COUNT] = {
                L"MD", L"H1", L"H2", L"B", L"I", L"S", L"U",
                L"\u2022", L"\u2611", L">", L"</>", L"\u30EA\u30F3\u30AF", L"#\u30BF\u30B0", L"\u753B\u50CF", L"\u672C\u6587\u8AAD\u8FBC"
            };
            int i;
            for (i = 0; i < FMT_BTN_COUNT; i++) {
                g_app.h_fmt[i] = CreateWindowW(L"BUTTON", flbls[i], WS_CHILD | BS_PUSHBUTTON,
                                               0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)(IDC_FMT_MODE + i), hi, NULL);
                SendMessageW(g_app.h_fmt[i], WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
            }
        }

        g_app.h_ac_list = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"LISTBOX", L"",
                                          WS_POPUP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
                                          0, 0, 260, 120, hwnd, (HMENU)IDC_AC_LIST, hi, NULL);

        g_app.h_tree = CreateWindowExW(0, WC_TREEVIEWW, L"",
                                       WS_CHILD | WS_VISIBLE | WS_VSCROLL | TVS_HASLINES | TVS_LINESATROOT |
                                       TVS_HASBUTTONS | TVS_SHOWSELALWAYS | TVS_FULLROWSELECT,
                                       0, 0, 0, 0, hwnd, (HMENU)IDC_TREE, hi, NULL);
        if (g_app.h_tree) {
            SendMessageW(g_app.h_tree, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
            TreeView_SetBkColor(g_app.h_tree, g_app.rctx.th.panel_bg);
            TreeView_SetTextColor(g_app.h_tree, g_app.rctx.th.text);
            TreeView_SetLineColor(g_app.h_tree, g_app.rctx.th.border);
        }

        {
            HWND ctrls[] = { g_app.h_proj, g_app.h_tree_btn, g_app.h_home, g_app.h_back, g_app.h_fwd, g_app.h_new, g_app.h_grep, g_app.h_filer, g_app.h_howm, g_app.h_clip_btn, g_app.h_pad_btn,
                             g_app.h_srch, g_app.h_sort, g_app.h_view, g_app.h_pin, g_app.h_theme, g_app.h_ac_list };
            int i;
            for (i = 0; i < (int)(sizeof(ctrls) / sizeof(ctrls[0])); i++)
                SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        }
        SendMessageW(g_app.h_editor, WM_SETFONT, (WPARAM)g_app.hfont_edit, TRUE);

        SendMessageW(g_app.h_sort, CB_ADDSTRING, 0, (LPARAM)L"\u66F4\u65B0\u65E5\u9806");
        SendMessageW(g_app.h_sort, CB_ADDSTRING, 0, (LPARAM)L"\u4F5C\u6210\u65E5\u9806");
        SendMessageW(g_app.h_sort, CB_ADDSTRING, 0, (LPARAM)L"\u30BF\u30A4\u30C8\u30EB\u9806");
        SendMessageW(g_app.h_sort, CB_ADDSTRING, 0, (LPARAM)L"\u30EA\u30F3\u30AF\u6570\u9806");
        SendMessageW(g_app.h_sort, CB_SETCURSEL, (WPARAM)g_app.sort_mode, 0);
        refresh_project_combo();

        g_app.orig_editor_proc = (WNDPROC)SetWindowLongPtrW(g_app.h_editor, GWLP_WNDPROC, (LONG_PTR)editor_sub_proc);
        g_app.orig_srch_proc   = (WNDPROC)SetWindowLongPtrW(g_app.h_srch,   GWLP_WNDPROC, (LONG_PTR)srch_sub_proc);

        g_app.h_tt = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
                                     WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                     CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                     hwnd, NULL, hi, NULL);
        if (g_app.h_tt) {
            SendMessageW(g_app.h_tt, TTM_ACTIVATE, TRUE, 0);
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_proj,     L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u5207\u66FF");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_tree_btn, L"\u30C4\u30EA\u30FC\u30DA\u30A4\u30F3\u5207\u66FF [Ctrl+Shift+L]");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_home,     L"\u30DB\u30FC\u30E0 (\u30AB\u30FC\u30C9\u4E00\u89A7) [Esc]");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_back,  L"\u623B\u308B [Alt+\u2190]");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fwd,   L"\u9032\u3080 [Alt+\u2192]");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_new,   L"\u65B0\u898F\u30DA\u30FC\u30B8 [Ctrl+N]");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_grep,  L"\u5168\u6587 Grep \u691C\u7D22 [Ctrl+Shift+F]");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_filer, L"\u30D5\u30A1\u30A4\u30E9\u30FC\u3067\u30ED\u30FC\u30AB\u30EB\u3092\u958B\u304F [Ctrl+Shift+O]");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_howm,     L"\u4E88\u5B9A\u30FBTODO (howm \u30EA\u30DE\u30A4\u30F3\u30C0) [Ctrl+Shift+T]");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_clip_btn, L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u304B\u3089\u65B0\u898F\u30E1\u30E2 [Ctrl+Alt+V] (Shift+\u30AF\u30EA\u30C3\u30AF\u3067\u81EA\u52D5\u76E3\u8996ON/OFF)");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_pad_btn,  L"\u7D19\u675F\u4ED8\u7B8B (\u30D1\u30E9\u30D1\u30E9\u30E1\u30E2) [Ctrl+Shift+P / Ctrl+Alt+S]");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_view,     L"\u8868\u793A\u30E2\u30FC\u30C9\u5207\u66FF (\u7DE8\u96C6/\u95B2\u89A7/\u5206\u5272)");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_pin,      L"\u30D4\u30F3\u7559\u3081");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_theme,    L"\u30C0\u30FC\u30AF/\u30E9\u30A4\u30C8\u30C6\u30FC\u30DE\u5207\u66FF");
            add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[0],   L"\u66F8\u5F0F\u30D0\u30FC\u306E\u633F\u5165\u8A18\u6CD5\u3092\u5207\u66FF (Markdown \u21D4 Cosense)");
        }

        tray_add(hwnd);
        RegisterHotKey(hwnd, HOTKEY_SCRAP, MOD_CONTROL | MOD_ALT, 'V');
        RegisterHotKey(hwnd, HOTKEY_PAD,   MOD_CONTROL | MOD_ALT, 'S');
        DragAcceptFiles(hwnd, TRUE);
        return 0;
    }

    case WM_DRAWITEM:
        if (lParam) {
            draw_toolbar_icon_button((const DRAWITEMSTRUCT *)lParam);
            return TRUE;
        }
        break;

    case WM_NOTIFY: {
        NMHDR *nm = (NMHDR *)lParam;
        if (nm && nm->idFrom == IDC_TREE) {
            if (nm->code == TVN_SELCHANGEDW && !g_app.in_tree_rebuild) {
                NMTREEVIEWW *tv = (NMTREEVIEWW *)lParam;
                int pidx = (int)tv->itemNew.lParam;
                if (pidx >= 0 && pidx < g_app.store.count) {
                    if (g_app.on_home || g_app.cur_page != pidx)
                        open_page_by_index(pidx, 1);
                }
                return 0;
            }
            if (nm->code == NM_DBLCLK) {
                HTREEITEM hSel = TreeView_GetSelection(g_app.h_tree);
                if (hSel) {
                    TVITEMW it;
                    memset(&it, 0, sizeof(it));
                    it.mask = TVIF_PARAM;
                    it.hItem = hSel;
                    if (TreeView_GetItem(g_app.h_tree, &it) && it.lParam <= -1000) {
                        int64_t rev_id = (int64_t)(-(INT_PTR)it.lParam - 1000);
                        if (MessageBoxW(hwnd, L"\u30B4\u30DF\u7BB1\u304B\u3089\u3053\u306E\u30E1\u30E2\u3092\u5FA9\u5143\u3057\u307E\u3059\u304B\uFF1F",
                                        APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                            restore_trash_revision(rev_id);
                        }
                        return 0;
                    }
                }
            }
            if (nm->code == NM_RCLICK) {
                POINT pt;
                TVHITTESTINFO ht;
                HTREEITEM hItem;
                GetCursorPos(&pt);
                memset(&ht, 0, sizeof(ht));
                ht.pt = pt;
                ScreenToClient(g_app.h_tree, &ht.pt);
                hItem = TreeView_HitTest(g_app.h_tree, &ht);
                if (hItem) {
                    TVITEMW it;
                    memset(&it, 0, sizeof(it));
                    it.mask = TVIF_PARAM;
                    it.hItem = hItem;
                    if (TreeView_GetItem(g_app.h_tree, &it)) {
                        int pidx = (int)it.lParam;
                        if (it.lParam <= -1000) {
                            HMENU hm = CreatePopupMenu();
                            int cmd;
                            AppendMenuW(hm, MF_STRING, IDM_CTX_RESTORE, L"\u3053\u306E\u30E1\u30E2\u3092\u5FA9\u5143");
                            cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                            DestroyMenu(hm);
                            if (cmd == IDM_CTX_RESTORE)
                                restore_trash_revision((int64_t)(-(INT_PTR)it.lParam - 1000));
                        } else if (pidx >= 0 && pidx < g_app.store.count) {
                            HMENU hm = CreatePopupMenu();
                            int cmd;
                            AppendMenuW(hm, MF_STRING, IDM_CTX_OPEN, L"\u958B\u304F");
                            AppendMenuW(hm, MF_STRING, IDM_CTX_EXT_ED, L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F");
                            AppendMenuW(hm, MF_STRING | (g_app.store.pages[pidx].pinned ? MF_CHECKED : 0),
                                        IDM_CTX_PIN, L"\u30D4\u30F3\u7559\u3081");
                            AppendMenuW(hm, MF_STRING, IDM_CTX_EXPLORE, L"\u30A8\u30AF\u30B9\u30D7\u30ED\u30FC\u30E9\u3067\u8868\u793A");
                            AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
                            AppendMenuW(hm, MF_STRING, IDM_CTX_DELETE, L"\u524A\u9664");
                            cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                            DestroyMenu(hm);
                            if (cmd == IDM_CTX_OPEN) {
                                open_page_by_index(pidx, 1);
                            } else if (cmd == IDM_CTX_EXT_ED) {
                                open_page_in_external_editor(pidx);
                            } else if (cmd == IDM_CTX_PIN) {
                                cs_store_toggle_pin(&g_app.store, pidx);
                                refresh_query();
                                refresh_tree();
                            } else if (cmd == IDM_CTX_EXPLORE) {
                                wchar_t arg[MAX_PATH * 3 + 16];
                                _snwprintf(arg, MAX_PATH * 3 + 15, L"/select,\"%ls\\%ls\"",
                                           g_app.store.notes_dir, g_app.store.pages[pidx].filename);
                                arg[MAX_PATH * 3 + 15] = L'\0';
                                ShellExecuteW(hwnd, L"open", L"explorer.exe", arg, NULL, SW_SHOWNORMAL);
                            } else if (cmd == IDM_CTX_DELETE) {
                                wchar_t msg_txt[320];
                                _snwprintf(msg_txt, 319, L"\u300C%ls\u300D\u3092\u524A\u9664\u3057\u307E\u3059\u304B\uFF1F",
                                           g_app.store.pages[pidx].title);
                                msg_txt[319] = L'\0';
                                if (MessageBoxW(hwnd, msg_txt, APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                                    db_cache_record_delete(&g_app.db, &g_app.store.pages[pidx]);
                                    cs_store_delete_page(&g_app.store, pidx);
                                    if (!g_app.on_home && g_app.cur_page == pidx) {
                                        g_app.dirty = 0;
                                        show_home();
                                    } else {
                                        refresh_query();
                                    }
                                    refresh_tree();
                                }
                            }
                        }
                    }
                }
                return 0;
            }
        }
        break;
    }

    case WM_SIZE:
        layout_controls();
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        paint_main(hwnd);
        return 0;

    case WM_CTLCOLOREDIT:
        if ((HWND)lParam == g_app.h_editor) {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, g_app.rctx.th.text);
            SetBkColor(hdc, g_app.rctx.th.card_bg);
            return (LRESULT)g_app.hbr_edit_bg;
        }
        break;

    case WM_TIMER:
        if (wParam == TIMER_AUTOSAVE) {
            flush_current_page();
        } else if (wParam == TIMER_STYLE) {
            KillTimer(hwnd, TIMER_STYLE);
            apply_wysiwyg_styles();
        }
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == IDC_EDITOR && code == EN_CHANGE) {
            if (!g_app.in_style_update && !g_app.on_home && g_app.cur_page >= 0) {
                g_app.dirty = 1;
                SetTimer(hwnd, TIMER_AUTOSAVE, 450, NULL);
                SetTimer(hwnd, TIMER_STYLE, 160, NULL);
                sync_live_preview_from_editor();
                update_window_title();
                update_status_bar();
                ac_update();
            }
            return 0;
        }
        if (id == IDC_EDIT_SRCH && code == EN_CHANGE) {
            GetWindowTextW(g_app.h_srch, g_app.query_text, 256);
            if (!g_app.on_home && g_app.query_text[0]) {
                show_home();
            } else {
                refresh_query();
            }
            return 0;
        }
        if (id == IDC_CMB_PROJ && code == CBN_SELCHANGE) {
            int sel = (int)SendMessageW(g_app.h_proj, CB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < g_app.proj_cnt)
                switch_project(g_app.projects[sel].dir);
            return 0;
        }
        if (id == IDC_CMB_SORT && code == CBN_SELCHANGE) {
            int s = (int)SendMessageW(g_app.h_sort, CB_GETCURSEL, 0, 0);
            if (s >= 0 && s <= 3) {
                g_app.sort_mode = s;
                save_ini();
                refresh_query();
                refresh_tree();
            }
            return 0;
        }
        if (id == IDC_AC_LIST && code == LBN_DBLCLK) {
            ac_commit();
            return 0;
        }

        switch (id) {
        case IDC_BTN_HOME:
        case IDM_VIEW_HOME:
            show_home();
            break;
        case IDC_BTN_TREE:
        case IDM_VIEW_TREE:
            g_app.show_tree = !g_app.show_tree;
            save_ini();
            layout_controls();
            update_toolbar_labels();
            InvalidateRect(hwnd, NULL, FALSE);
            break;
        case IDC_BTN_BACK:
        case IDM_VIEW_BACK:
            if (g_app.hist_pos > 0) {
                g_app.hist_pos--;
                open_page_by_index(g_app.hist[g_app.hist_pos], 0);
            }
            break;
        case IDC_BTN_FWD:
        case IDM_VIEW_FWD:
            if (g_app.hist_pos >= 0 && g_app.hist_pos + 1 < g_app.hist_cnt) {
                g_app.hist_pos++;
                open_page_by_index(g_app.hist[g_app.hist_pos], 0);
            }
            break;
        case IDC_BTN_NEW:
        case IDM_NEW_PAGE:
            create_new_page_prompt();
            break;
        case IDC_BTN_GREP:
        case IDM_EDIT_GREP:
            show_grep_window();
            break;
        case IDC_BTN_FILER:
        case IDM_OPEN_FILER:
            open_in_external_filer();
            break;
        case IDC_BTN_HOWM:
        case IDM_VIEW_HOWM:
            show_howm_window();
            break;
        case IDC_BTN_CLIP:
            if (GetKeyState(VK_SHIFT) & 0x8000) set_clip_watch(!g_app.clip_watch);
            else scrap_from_clipboard(0);
            break;
        case IDM_CLIP_SCRAP:
            scrap_from_clipboard(0);
            break;
        case IDM_CLIP_WATCH:
            set_clip_watch(!g_app.clip_watch);
            break;
        case IDC_BTN_PAD:
        case IDM_VIEW_PAD:
            show_pad_window();
            break;
        case IDM_TRAY_MIN:
            g_app.tray_minimize = !g_app.tray_minimize;
            save_ini();
            update_toolbar_labels();
            break;
        case IDM_TRAY_SHOW:
            ShowWindow(hwnd, SW_SHOW);
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
            break;
        case IDM_TRAY_EXIT:
            g_app.force_exit = 1;
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
            break;
        case IDM_INSERT_HOWM:
            do_insert_howm_reminder();
            break;
        case IDM_SET_EXT_FILER:
            do_select_external_filer();
            break;
        case IDM_CLR_EXT_FILER:
            g_app.ext_filer[0] = L'\0';
            save_ini();
            break;
        case IDM_SET_SUSIE_DIR: {
            BROWSEINFOW bi;
            PIDLIST_ABSOLUTE pidl;
            wchar_t dir[MAX_PATH * 2];
            memset(&bi, 0, sizeof(bi));
            bi.hwndOwner = hwnd;
            bi.lpszTitle = L"Susie \u30D7\u30E9\u30B0\u30A4\u30F3 (*.sph) \u30D5\u30A9\u30EB\u30C0\u3092\u9078\u629E";
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            pidl = SHBrowseForFolderW(&bi);
            if (pidl) {
                if (SHGetPathFromIDListW(pidl, dir)) {
                    wcsncpy(g_app.susie_dir, dir, MAX_PATH * 2 - 1);
                    g_app.susie_dir[MAX_PATH * 2 - 1] = L'\0';
                    save_ini();
                    reload_ext_plugins();
                    cs_store_reload(&g_app.store);
                    InvalidateRect(hwnd, NULL, FALSE);
                }
                CoTaskMemFree(pidl);
            }
            break;
        }
        case IDM_CLR_SUSIE_DIR:
            g_app.susie_dir[0] = L'\0';
            save_ini();
            reload_ext_plugins();
            InvalidateRect(hwnd, NULL, FALSE);
            break;
        case IDM_SET_DLL_DIR: {
            BROWSEINFOW bi;
            PIDLIST_ABSOLUTE pidl;
            wchar_t dir[MAX_PATH * 2];
            memset(&bi, 0, sizeof(bi));
            bi.hwndOwner = hwnd;
            bi.lpszTitle = L"onigmo.dll / bregonig.dll / migemo.dll \u304C\u3042\u308B\u30D5\u30A9\u30EB\u30C0\u3092\u9078\u629E";
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            pidl = SHBrowseForFolderW(&bi);
            if (pidl) {
                if (SHGetPathFromIDListW(pidl, dir)) {
                    wcsncpy(g_app.dll_dir, dir, MAX_PATH * 2 - 1);
                    g_app.dll_dir[MAX_PATH * 2 - 1] = L'\0';
                    save_ini();
                    reload_ext_plugins();
                }
                CoTaskMemFree(pidl);
            }
            break;
        }
        case IDM_CLR_DLL_DIR:
            g_app.dll_dir[0] = L'\0';
            save_ini();
            reload_ext_plugins();
            break;
        case IDM_EXT_STATUS: {
            wchar_t msg_txt[1024];
            const wchar_t *rx_name = ext_regex_backend_name();
            _snwprintf(msg_txt, 1023,
                L"\u3010\u62E1\u5F35\u30D7\u30E9\u30B0\u30A4\u30F3\u30FBDLL \u8AAD\u8FBC\u72B6\u614B\u3011\n\n"
                L"\u30FB\u6B63\u898F\u8868\u73FE DLL: %ls\n"
                L"\u30FBMigemo (migemo.dll + \u8F9E\u66F8): %ls\n"
                L"\u30FBSusie \u30D7\u30E9\u30B0\u30A4\u30F3 (*.sph): %d \u500B\n\n"
                L"\u3010\u691C\u7D22\u5148\u30D5\u30A9\u30EB\u30C0\u3011\n"
                L"Susie: %ls\n"
                L"\u5916\u90E8 DLL: %ls\n\n"
                L"\u203B exe \u3068\u540C\u968E\u5C64\u306E susie\\ / dll\\ \u3084\u76F4\u4E0B\u304B\u3089\u3082\u81EA\u52D5\u8AAD\u8FBC\u3057\u307E\u3059\u3002",
                rx_name ? rx_name : L"\u672A\u8AAD\u8FBC (onigmo.dll / bregonig.dll \u3092\u914D\u7F6E)",
                ext_migemo_is_ready() ? L"\u6709\u52B9" : L"\u672A\u8AAD\u8FBC (migemo.dll + dict\\migemo-dict + \u6B63\u898F\u8868\u73FE DLL \u304C\u5FC5\u8981)",
                susie_plugin_count(),
                g_app.susie_dir[0] ? g_app.susie_dir : L"(\u672A\u6307\u5B9A: exe \u30D5\u30A9\u30EB\u30C0 / susie\\)",
                g_app.dll_dir[0] ? g_app.dll_dir : L"(\u672A\u6307\u5B9A: exe \u30D5\u30A9\u30EB\u30C0 / dll\\)");
            msg_txt[1023] = L'\0';
            MessageBoxW(hwnd, msg_txt, APP_TITLE, MB_OK | MB_ICONINFORMATION);
            break;
        }
        case IDM_PROJ_NEW:
            do_create_new_project();
            break;
        case IDM_PROJ_ADD:
            do_add_project_folder();
            break;
        case IDM_PROJ_REMOVE:
            do_remove_current_project();
            break;
        case IDM_DB_RESTORE_REV:
            do_db_restore_revision();
            break;
        case IDM_DB_RESTORE_ALL:
            do_db_restore_all();
            break;
        case IDM_DB_BACKUP:
            do_db_backup();
            break;
        case IDM_CONV_TO_MD:
            do_convert_current_page(1);
            break;
        case IDM_CONV_TO_CS:
            do_convert_current_page(0);
            break;
        case IDC_BTN_IMG:
        case IDM_INSERT_IMG:
            do_insert_image_dialog();
            break;
        case IDC_BTN_VIEW:
            g_app.view_mode = (g_app.view_mode + 1) % 3;
            save_ini();
            layout_controls();
            update_toolbar_labels();
            InvalidateRect(hwnd, NULL, FALSE);
            break;
        case IDM_VIEW_SPLIT:
        case IDM_VIEW_EDIT:
        case IDM_VIEW_READ:
            g_app.view_mode = (id == IDM_VIEW_SPLIT) ? VIEW_SPLIT : (id == IDM_VIEW_EDIT ? VIEW_EDIT : VIEW_READ);
            save_ini();
            layout_controls();
            update_toolbar_labels();
            InvalidateRect(hwnd, NULL, FALSE);
            break;
        case IDC_BTN_PIN:
        case IDM_VIEW_PIN:
            if (!g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count) {
                cs_store_toggle_pin(&g_app.store, g_app.cur_page);
                update_toolbar_labels();
                refresh_tree();
            }
            break;
        case IDC_BTN_THEME:
        case IDM_VIEW_DARK:
            g_app.dark_mode = !g_app.dark_mode;
            cs_render_set_dark(&g_app.rctx, g_app.dark_mode);
            update_theme_brushes();
            save_ini();
            update_toolbar_labels();
            InvalidateRect(hwnd, NULL, TRUE);
            InvalidateRect(g_app.h_editor, NULL, TRUE);
            apply_wysiwyg_styles();
            break;
        case IDC_FMT_MODE:
            g_app.fmt_syntax = !g_app.fmt_syntax;
            save_ini();
            update_toolbar_labels();
            break;
        case IDC_FMT_H1:
            if (!g_app.fmt_syntax) editor_prefix_current_line(L"# ");
            else editor_wrap_selection(L"[*** ", L"]", L"\u5927\u898B\u51FA\u3057");
            break;
        case IDC_FMT_H2:
            if (!g_app.fmt_syntax) editor_prefix_current_line(L"## ");
            else editor_wrap_selection(L"[** ", L"]", L"\u4E2D\u898B\u51FA\u3057");
            break;
        case IDC_FMT_BOLD:
            if (!g_app.fmt_syntax) editor_wrap_selection(L"**", L"**", L"\u592A\u5B57");
            else editor_wrap_selection(L"[* ", L"]", L"\u592A\u5B57");
            break;
        case IDC_FMT_ITALIC:
            if (!g_app.fmt_syntax) editor_wrap_selection(L"*", L"*", L"\u659C\u4F53");
            else editor_wrap_selection(L"[/ ", L"]", L"\u659C\u4F53");
            break;
        case IDC_FMT_STRIKE:
            if (!g_app.fmt_syntax) editor_wrap_selection(L"~~", L"~~", L"\u6253\u6D88");
            else editor_wrap_selection(L"[- ", L"]", L"\u6253\u6D88");
            break;
        case IDC_FMT_UNDER:
            editor_wrap_selection(L"[_ ", L"]", L"\u4E0B\u7DDA");
            break;
        case IDC_FMT_BULLET:
            if (!g_app.fmt_syntax) editor_prefix_current_line(L"- ");
            else editor_indent_line(0);
            break;
        case IDC_FMT_TODO:
            editor_prefix_current_line(L"- [ ] ");
            break;
        case IDC_FMT_QUOTE:
            editor_prefix_current_line(L"> ");
            break;
        case IDC_FMT_CODE:
            editor_wrap_selection(L"`", L"`", L"code");
            break;
        case IDC_FMT_LINK:
            if (!g_app.fmt_syntax) editor_wrap_selection(L"[[", L"]]", L"\u30EA\u30F3\u30AF");
            else editor_wrap_selection(L"[", L"]", L"\u30EA\u30F3\u30AF");
            break;
        case IDC_FMT_TAG:
            editor_wrap_selection(L"#", L" ", L"\u30BF\u30B0");
            break;
        case IDC_FMT_IMG:
            do_insert_image_dialog();
            break;
        case IDC_FMT_INFILE:
        case IDM_INSERT_TEXT:
            do_insert_text_file_body();
            break;
        case IDM_OPEN_EXT_ED:
            if (!g_app.on_home && g_app.cur_page >= 0)
                open_page_in_external_editor(g_app.cur_page);
            break;
        case IDM_SET_EXT_ED:
            do_select_external_editor();
            break;
        case IDM_CLR_EXT_ED:
            g_app.ext_editor[0] = L'\0';
            save_ini();
            break;
        case IDM_EDIT_UNDO:   SendMessageW(g_app.h_editor, WM_UNDO, 0, 0); break;
        case IDM_EDIT_CUT:    SendMessageW(g_app.h_editor, WM_CUT, 0, 0); break;
        case IDM_EDIT_COPY:   SendMessageW(g_app.h_editor, WM_COPY, 0, 0); break;
        case IDM_EDIT_PASTE:
            if (!editor_try_paste_image())
                SendMessageW(g_app.h_editor, WM_PASTE, 0, 0);
            break;
        case IDM_EDIT_INDENT: editor_indent_line(0); break;
        case IDM_EDIT_UNIND:  editor_indent_line(1); break;
        case IDM_EDIT_JUMP:   editor_jump_link_at_caret(); break;
        case IDM_IMPORT_JSON:
            do_import_json();
            break;
        case IDM_EXPORT_JSON:
            do_export_json();
            break;
        case IDM_EXPORT_HTML:
            do_export_html();
            break;
        case IDM_IMPORT_TEXT:
            do_import_text();
            break;
        case IDM_IMPORT_OBSIDIAN:
            do_import_obsidian_vault(NULL);
            break;
        case IDM_EXT_MD:
        case IDM_EXT_SB:
        case IDM_EXT_TXT:
            g_app.store.default_ext = (id == IDM_EXT_SB) ? CS_EXT_SB : (id == IDM_EXT_TXT ? CS_EXT_TXT : CS_EXT_MD);
            save_ini();
            update_toolbar_labels();
            break;
        case IDM_EXIT:
            g_app.force_exit = 1;
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
            break;
        case IDM_HELP_KEYS:
            MessageBoxW(hwnd,
                L"HopNote " HN_W(HOPNOTE_VERSION) L" (" HN_W(HOPNOTE_BUILD_DATE) L")\n"
                L"Cosense / Markdown \u4E21\u5BFE\u5FDC\u30ED\u30FC\u30AB\u30EB\u30E1\u30E2\n\n"
                L"\u30FB\u30EA\u30F3\u30AF: [\u30EA\u30F3\u30AF] / [[\u30EA\u30F3\u30AF]] / #\u30BF\u30B0\n"
                L"\u30FB\u898B\u51FA\u3057\u30FB\u88C5\u98FE: [* \u592A\u5B57] [** \u4E2D] [*** \u5927] / # ## ### / **\u592A\u5B57** / `\u30B3\u30FC\u30C9`\n"
                L"\u30FB\u753B\u50CF: Ctrl+V (\u753B\u50CF\u30FB\u753B\u50CF\u30D5\u30A1\u30A4\u30EB) \u307E\u305F\u306F D&D \u3067 _assets/ \u3078\u4FDD\u5B58\u3057\u3066\u8868\u793A\n"
                L"\u30FB\u88DC\u5B8C: [ \u307E\u305F\u306F [[ \u5165\u529B\u3067\u30DA\u30FC\u30B8\u30BF\u30A4\u30C8\u30EB\u88DC\u5B8C\n"
                L"\u30FB\u79FB\u52D5: Ctrl+\u30AF\u30EA\u30C3\u30AF \u307E\u305F\u306F F3 / Alt+\u2190\u2192 (\u5C65\u6B74) / Esc (\u4E00\u89A7)\n"
                L"\u30FBhowm: [YYYY-MM-DD]@ / ! / + / - / ~ / . (Ctrl+Shift+T \u4E88\u5B9A\u30FBTODO / Ctrl+Shift+D \u633F\u5165 / >>> \u30AD\u30FC\u30EF\u30FC\u30C9)\n"
                L"\u30FB\u691C\u7D22: Ctrl+K / Ctrl+Shift+F (Grep) / Ctrl+N (\u65B0\u898F) / F5 (\u518D\u8AAD\u8FBC)",
                APP_TITLE, MB_OK | MB_ICONINFORMATION);
            break;
        case IDM_OPEN_FOLDER:
            ShellExecuteW(hwnd, L"open", g_app.store.notes_dir, NULL, NULL, SW_SHOWNORMAL);
            break;
        case IDM_RELOAD:
            flush_current_page();
            cs_render_clear_img_cache();
            cs_store_reload(&g_app.store);
            db_cache_sync_store(&g_app.db, &g_app.store);
            show_home();
            if (g_app.h_howm_wnd && IsWindowVisible(g_app.h_howm_wnd))
                howm_refresh();
            refresh_tree();
            break;
        case IDM_DELETE_PAGE:
            if (!g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count) {
                wchar_t msg_txt[320];
                _snwprintf(msg_txt, 319, L"\u300C%ls\u300D\u3092\u524A\u9664\u3057\u307E\u3059\u304B\uFF1F",
                           g_app.store.pages[g_app.cur_page].title);
                msg_txt[319] = L'\0';
                if (MessageBoxW(hwnd, msg_txt, APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    g_app.dirty = 0;
                    db_cache_record_delete(&g_app.db, &g_app.store.pages[g_app.cur_page]);
                    cs_store_delete_page(&g_app.store, g_app.cur_page);
                    refresh_tree();
                    g_app.hist_cnt = 0;
                    g_app.hist_pos = -1;
                    show_home();
                }
            }
            break;
        }
        return 0;
    }

    case WM_MOUSEMOVE: {
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        POINT pt = { x, y };
        if (g_app.on_home) {
            int hi = cs_hit_test(&g_app.grid_hits, x, y);
            int hp = (hi >= 0) ? g_app.grid_hits.items[hi].page_idx : -1;
            if (hp != g_app.grid_hover_page) {
                g_app.grid_hover_page = hp;
                InvalidateRect(hwnd, &g_app.rc_grid, FALSE);
            }
            SetCursor(LoadCursorW(NULL, (hp >= 0) ? IDC_HAND : IDC_ARROW));
        } else {
            if (PtInRect(&g_app.rc_hops, pt)) {
                int hi = cs_hit_test(&g_app.hops_hits, x, y);
                if (hi != g_app.hops_hover_hit) {
                    g_app.hops_hover_hit = hi;
                    InvalidateRect(hwnd, &g_app.rc_hops, FALSE);
                }
                SetCursor(LoadCursorW(NULL, (hi >= 0) ? IDC_HAND : IDC_ARROW));
            } else if (PtInRect(&g_app.rc_imgstrip, pt)) {
                int hi = cs_hit_test(&g_app.imgstrip_hits, x, y);
                SetCursor(LoadCursorW(NULL, (hi >= 0) ? IDC_HAND : IDC_ARROW));
            } else if (PtInRect(&g_app.rc_preview, pt)) {
                int hi = cs_hit_test(&g_app.prev_hits, x, y);
                SetCursor(LoadCursorW(NULL, (hi >= 0) ? IDC_HAND : IDC_ARROW));
            } else {
                SetCursor(LoadCursorW(NULL, IDC_ARROW));
            }
        }
        return 0;
    }

    case WM_LBUTTONDBLCLK: {
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        POINT pt = { x, y };
        if (!g_app.on_home && PtInRect(&g_app.rc_preview, pt)) {
            if (g_app.view_mode == VIEW_READ) {
                g_app.view_mode = VIEW_EDIT;
                save_ini();
                layout_controls();
                update_toolbar_labels();
                InvalidateRect(hwnd, NULL, FALSE);
            }
            SetFocus(g_app.h_editor);
        }
        return 0;
    }

    case WM_LBUTTONUP: {
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        POINT pt = { x, y };
        if (g_app.on_home) {
            int hi = cs_hit_test(&g_app.grid_hits, x, y);
            if (hi >= 0) open_page_by_index(g_app.grid_hits.items[hi].page_idx, 1);
        } else if (PtInRect(&g_app.rc_imgstrip, pt)) {
            int hi = cs_hit_test(&g_app.imgstrip_hits, x, y);
            if (hi >= 0 && g_app.imgstrip_hits.items[hi].target[0]) {
                ShellExecuteW(hwnd, L"open", g_app.imgstrip_hits.items[hi].target, NULL, NULL, SW_SHOWNORMAL);
            }
        } else if (PtInRect(&g_app.rc_preview, pt)) {
            int hi = cs_hit_test(&g_app.prev_hits, x, y);
            if (hi >= 0) open_page_by_title(g_app.prev_hits.items[hi].target, 1);
        } else if (PtInRect(&g_app.rc_hops, pt)) {
            int hi = cs_hit_test(&g_app.hops_hits, x, y);
            if (hi >= 0) {
                const CsHitItem *it = &g_app.hops_hits.items[hi];
                if (it->kind == 0) open_page_by_index(it->page_idx, 1);
                else open_page_by_title(it->target, 1);
            }
        }
        return 0;
    }

    case WM_RBUTTONUP: {
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        if (g_app.on_home) {
            int hi = cs_hit_test(&g_app.grid_hits, x, y);
            if (hi >= 0) {
                int pidx = g_app.grid_hits.items[hi].page_idx;
                HMENU hm = CreatePopupMenu();
                POINT pt = { x, y };
                int cmd;
                ClientToScreen(hwnd, &pt);
                AppendMenuW(hm, MF_STRING, IDM_CTX_OPEN, L"\u958B\u304F");
                AppendMenuW(hm, MF_STRING, IDM_CTX_EXT_ED, L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F");
                AppendMenuW(hm, MF_STRING | (g_app.store.pages[pidx].pinned ? MF_CHECKED : 0),
                            IDM_CTX_PIN, L"\u30D4\u30F3\u7559\u3081");
                AppendMenuW(hm, MF_STRING, IDM_CTX_EXPLORE, L"\u30A8\u30AF\u30B9\u30D7\u30ED\u30FC\u30E9\u3067\u8868\u793A");
                AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
                AppendMenuW(hm, MF_STRING, IDM_CTX_DELETE, L"\u524A\u9664");
                SetForegroundWindow(hwnd);
                cmd = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                PostMessageW(hwnd, WM_NULL, 0, 0);
                DestroyMenu(hm);
                if (cmd == IDM_CTX_OPEN) {
                    open_page_by_index(pidx, 1);
                } else if (cmd == IDM_CTX_EXT_ED) {
                    open_page_in_external_editor(pidx);
                } else if (cmd == IDM_CTX_PIN) {
                    cs_store_toggle_pin(&g_app.store, pidx);
                    refresh_query();
                } else if (cmd == IDM_CTX_EXPLORE) {
                    wchar_t arg[MAX_PATH * 2 + 16];
                    _snwprintf(arg, MAX_PATH * 2 + 15, L"/select,\"%ls\\%ls\"",
                               g_app.store.notes_dir, g_app.store.pages[pidx].filename);
                    arg[MAX_PATH * 2 + 15] = L'\0';
                    ShellExecuteW(hwnd, L"open", L"explorer.exe", arg, NULL, SW_SHOWNORMAL);
                } else if (cmd == IDM_CTX_DELETE) {
                    wchar_t q[320];
                    _snwprintf(q, 319, L"\u300C%ls\u300D\u3092\u524A\u9664\u3057\u307E\u3059\u304B\uFF1F",
                               g_app.store.pages[pidx].title);
                    q[319] = L'\0';
                    if (MessageBoxW(hwnd, q, APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        db_cache_record_delete(&g_app.db, &g_app.store.pages[pidx]);
                        cs_store_delete_page(&g_app.store, pidx);
                        refresh_query();
                        update_window_title();
                    }
                }
            }
        }
        return 0;
    }

    case WM_MOUSEWHEEL: {
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        int step = (delta > 0) ? -48 : 48;
        ScreenToClient(hwnd, &pt);
        if (g_app.on_home) {
            int max_s = g_app.grid_content_h - (g_app.rc_grid.bottom - g_app.rc_grid.top);
            if (max_s < 0) max_s = 0;
            g_app.grid_scroll += step;
            if (g_app.grid_scroll < 0) g_app.grid_scroll = 0;
            if (g_app.grid_scroll > max_s) g_app.grid_scroll = max_s;
            InvalidateRect(hwnd, &g_app.rc_grid, FALSE);
        } else if (PtInRect(&g_app.rc_preview, pt)) {
            int max_s = g_app.prev_content_h - (g_app.rc_preview.bottom - g_app.rc_preview.top);
            if (max_s < 0) max_s = 0;
            g_app.prev_scroll += step;
            if (g_app.prev_scroll < 0) g_app.prev_scroll = 0;
            if (g_app.prev_scroll > max_s) g_app.prev_scroll = max_s;
            InvalidateRect(hwnd, &g_app.rc_preview, FALSE);
        } else if (PtInRect(&g_app.rc_hops, pt)) {
            int max_s = g_app.hops_content_h - (g_app.rc_hops.bottom - g_app.rc_hops.top);
            if (max_s < 0) max_s = 0;
            g_app.hops_scroll += step;
            if (g_app.hops_scroll < 0) g_app.hops_scroll = 0;
            if (g_app.hops_scroll > max_s) g_app.hops_scroll = max_s;
            InvalidateRect(hwnd, &g_app.rc_hops, FALSE);
        }
        return 0;
    }

    case WM_DROPFILES: {
        HDROP hd = (HDROP)wParam;
        UINT n = DragQueryFileW(hd, 0xFFFFFFFF, NULL, 0);
        UINT i;
        for (i = 0; i < n; i++) {
            wchar_t fpath[MAX_PATH * 2];
            if (DragQueryFileW(hd, i, fpath, MAX_PATH * 2) > 0) {
                DWORD attr = GetFileAttributesW(fpath);
                const wchar_t *ext = wcsrchr(fpath, L'.');
                if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
                    do_import_obsidian_vault(fpath);
                } else if (ext && _wcsicmp(ext, L".json") == 0) {
                    int cnt = 0;
                    int conv_md = (MessageBoxW(g_app.hwnd,
                        L"Cosense \u8A18\u6CD5\u3092 Markdown \u8A18\u6CD5\u306B\u5909\u63DB\u3057\u3066\u53D6\u308A\u8FBC\u307F\u307E\u3059\u304B\uFF1F",
                        APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) ? 1 : 0;
                    flush_current_page();
                    if (cs_store_import_cosense_json(&g_app.store, fpath, &cnt, conv_md)) {
                        db_cache_sync_store(&g_app.db, &g_app.store);
                        show_home();
                    }
                } else if (ext && (_wcsicmp(ext, L".md") == 0 || _wcsicmp(ext, L".sb") == 0 ||
                                   _wcsicmp(ext, L".scb") == 0 || _wcsicmp(ext, L".txt") == 0)) {
                    int idx;
                    flush_current_page();
                    idx = cs_store_import_text_file(&g_app.store, fpath);
                    if (idx >= 0) open_page_by_index(idx, 1);
                } else if (!g_app.on_home && is_supported_img_ext(fpath)) {
                    wchar_t rel[MAX_PATH];
                    if (cs_store_copy_asset_file(&g_app.store, fpath, rel, MAX_PATH))
                        insert_image_token_and_show(rel);
                }
            }
        }
        DragFinish(hd);
        return 0;
    }

    case WM_KEYDOWN: {
        int ctrl = (GetKeyState(VK_CONTROL) & 0x8000) ? 1 : 0;
        int shift = (GetKeyState(VK_SHIFT) & 0x8000) ? 1 : 0;
        if (ctrl && shift && wParam == 'F') {
            show_grep_window();
            return 0;
        }
        if (ctrl && shift && wParam == 'O') {
            open_in_external_filer();
            return 0;
        }
        if (ctrl && shift && wParam == 'T') {
            show_howm_window();
            return 0;
        }
        if (ctrl && shift && wParam == 'D') {
            do_insert_howm_reminder();
            return 0;
        }
        if (ctrl && shift && wParam == 'L') {
            SendMessageW(hwnd, WM_COMMAND, IDM_VIEW_TREE, 0);
            return 0;
        }
        if (ctrl && shift && wParam == 'P') {
            show_pad_window();
            return 0;
        }
        if ((ctrl && wParam == 'K') || (!ctrl && wParam == VK_OEM_2 && g_app.on_home)) {
            SetFocus(g_app.h_srch);
            SendMessageW(g_app.h_srch, EM_SETSEL, 0, -1);
            return 0;
        }
        if (ctrl && wParam == 'E' && !g_app.on_home) {
            open_page_in_external_editor(g_app.cur_page);
            return 0;
        }
        if (ctrl && wParam == 'N') {
            create_new_page_prompt();
            return 0;
        }
        if (wParam == VK_F5) {
            SendMessageW(hwnd, WM_COMMAND, IDM_RELOAD, 0);
            return 0;
        }
        if (wParam == VK_ESCAPE && !g_app.on_home) {
            show_home();
            return 0;
        }
        break;
    }

    case WM_SYSKEYDOWN:
        if (wParam == VK_LEFT) {
            SendMessageW(hwnd, WM_COMMAND, IDC_BTN_BACK, 0);
            return 0;
        }
        if (wParam == VK_RIGHT) {
            SendMessageW(hwnd, WM_COMMAND, IDC_BTN_FWD, 0);
            return 0;
        }
        break;

    case WM_ACTIVATE:
        if (LOWORD(wParam) != WA_INACTIVE) {
            check_external_file_reload();
        }
        break;

    case WM_CLIPBOARDUPDATE:
        if (g_app.clip_watch) {
            DWORD seq = GetClipboardSequenceNumber();
            if (seq != g_app.last_clip_seq) {
                HWND hfg = GetForegroundWindow();
                g_app.last_clip_seq = seq;
                if (hfg != g_app.hwnd && hfg != g_app.h_pad_wnd)
                    scrap_from_clipboard(1);
            }
        }
        return 0;

    case WM_HOTKEY:
        if (wParam == HOTKEY_SCRAP) scrap_from_clipboard(1);
        else if (wParam == HOTKEY_PAD) show_pad_window();
        return 0;

    case WM_TRAYICON:
        if (lParam == WM_LBUTTONUP || lParam == WM_LBUTTONDBLCLK) {
            ShowWindow(hwnd, SW_SHOW);
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
        } else if (lParam == WM_RBUTTONUP) {
            tray_show_menu(hwnd);
        }
        return 0;

    case WM_CLOSE:
        flush_current_page();
        save_ini();
        if (g_app.tray_minimize && !g_app.force_exit) {
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        UnregisterHotKey(hwnd, HOTKEY_SCRAP);
        UnregisterHotKey(hwnd, HOTKEY_PAD);
        set_clip_watch(0);
        tray_remove(hwnd);
        if (g_app.h_pad_wnd && IsWindow(g_app.h_pad_wnd)) DestroyWindow(g_app.h_pad_wnd);
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSEXW wc;
    MSG msg;
    wchar_t notes_dir[MAX_PATH * 2];

    (void)hPrev;
    (void)lpCmdLine;

    harden_dll_search_order();
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    InitCommonControls();

    memset(&g_app, 0, sizeof(g_app));
    g_app.on_home = 1;
    g_app.cur_page = -1;
    g_app.hist_pos = -1;
    g_app.grid_hover_page = -1;
    g_app.hops_hover_hit = -1;
    g_app.ac_bracket_pos = -1;

    {
        int def_ext;
        load_ini(notes_dir, MAX_PATH * 2);
        def_ext = g_app.store.default_ext;
        reload_ext_plugins();
        cs_store_init(&g_app.store, notes_dir);
        g_app.store.default_ext = def_ext;
    }
    cs_store_reload(&g_app.store);
    seed_welcome_notes_if_empty();
    if (db_cache_open(&g_app.db, g_app.store.notes_dir))
        db_cache_sync_store(&g_app.db, &g_app.store);
    init_projects_list();

    cs_render_init(&g_app.rctx, g_app.dark_mode);
    update_theme_brushes();

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = main_wnd_proc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"HopNoteMainClass";
    RegisterClassExW(&wc);

    g_app.hwnd = CreateWindowExW(
        0, wc.lpszClassName, APP_TITLE,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1120, 740,
        NULL, NULL, hInst, NULL);
    if (!g_app.hwnd) return 1;

    refresh_query();
    refresh_tree();
    update_toolbar_labels();
    update_window_title();
    ShowWindow(g_app.hwnd, nCmdShow ? nCmdShow : SW_SHOW);
    UpdateWindow(g_app.hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    free(g_app.query_idx);
    free(g_app.live_text);
    free(g_app.grep_hits);
    free(g_app.howm_items);
    free(g_app.pad_order);
    cs_hop_result_free(&g_app.hops);
    cs_hit_free(&g_app.grid_hits);
    cs_hit_free(&g_app.prev_hits);
    cs_hit_free(&g_app.imgstrip_hits);
    cs_hit_free(&g_app.hops_hits);
    cs_render_free(&g_app.rctx);
    ext_search_shutdown();
    susie_shutdown();
    db_cache_close(&g_app.db);
    cs_store_free(&g_app.store);
    if (g_app.hbr_edit_bg) DeleteObject(g_app.hbr_edit_bg);
    if (g_app.hbr_bar_bg)  DeleteObject(g_app.hbr_bar_bg);
    if (g_app.hbr_pad_bg)  DeleteObject(g_app.hbr_pad_bg);
    if (g_app.hfont_ui)    DeleteObject(g_app.hfont_ui);
    if (g_app.hfont_edit)  DeleteObject(g_app.hfont_edit);
    if (g_app.h_riched_dll) FreeLibrary(g_app.h_riched_dll);
    CoUninitialize();
    return 0;
}
