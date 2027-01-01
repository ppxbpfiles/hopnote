#define WIN32_LEAN_AND_MEAN
#include "store.h"
#include "vault.h"
#include "render.h"
#include "db_cache.h"
#include "susie_img.h"
#include "ext_search.h"
#include "textpack.h"
#include "settings_dlg.h"
#include "export_pdf.h"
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
#include <ole2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <time.h>

#define APP_TITLE       L"HopNote"
#define TR(ja, en)      (g_app.ui_lang ? (en) : (ja))
#define TIMER_AUTOSAVE  1
#define TIMER_STYLE     2
#define TIMER_FILTER_HIST 3
#define MAX_FILTER_HIST 24
#define TOOLBAR_H       38
#define FMTBAR_H        32
#define STATUSBAR_H     22
#define HOPS_PANEL_H    206
#define IDI_APP_ICON    101
#define WM_TRAYICON     (WM_APP + 10)
#define WM_SHOW_CHEATSHEET (WM_APP + 20)
#define WM_SHOW_MAIN       (WM_APP + 21)
#ifndef WM_CLIPBOARDUPDATE
#define WM_CLIPBOARDUPDATE 0x031D
#endif
#define HOTKEY_SCRAP    1
#define HOTKEY_PAD      2
#define HOTKEY_HELP     3
#define HOTKEY_SNIPPET  4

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
    IDC_BTN_HOMELIST = 1023,
    IDC_BTN_HELP     = 1024,
    IDC_BTN_SRCH_CLR = 1025,
    IDC_BTN_SRCH_HIST = 1026,
    IDC_BTN_CALENDAR  = 1027,
    IDC_BTN_TOOLS     = 1028,
    IDC_BTN_SETTINGS  = 1098,
    IDC_FMT_MORE      = 1099,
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
    IDC_HOWM_TOPMOST   = 1065,

    /* Kami Pad (desktop sticky-stack) window controls */
    IDC_PAD_PREV = 1070,
    IDC_PAD_NEXT = 1071,
    IDC_PAD_NEW  = 1072,
    IDC_PAD_DROP = 1073,
    IDC_PAD_TOP  = 1074,
    IDC_PAD_STAT = 1075,
    IDC_PAD_EDIT = 1076,
    IDC_PAD_COL  = 1077,
    IDC_PAD_ALP  = 1078,
    IDC_PAD_CLS  = 1079,
    IDC_PAD_SRCH_CLR  = 1092,
    IDC_PAD_SRCH_HIST = 1093,
    IDC_PAD_SRCH_EDIT = 1094,
    IDC_PAD_SRCH_BTN  = 1095,
    IDC_PAD_SORT      = 1096,
    IDC_PAD_MODE      = 1097,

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
    IDC_FMT_INFILE = 1043,
    IDC_FMT_HOWM   = 1044,
    IDC_FMT_UP     = 1045,
    IDC_FMT_DOWN   = 1046,
    IDC_FMT_ATTACH = 1047,
    IDC_FMT_SNIP   = 1048,
    IDC_FMT_HELP   = 1049,
    IDC_FMT_DEL    = 1050,
    IDC_FMT_TABLE  = 1051,

    /* Read-only mode action bar buttons */
    IDC_READ_EXTED  = 1080,
    IDC_READ_EDIT   = 1081,
    IDC_READ_DUP    = 1082,
    IDC_READ_MOVE   = 1083,
    IDC_READ_ATTACH = 1084,
    IDC_READ_DEL    = 1085,
    IDC_READ_HELP   = 1086
};

#define FMT_BTN_COUNT  23
#define READ_BTN_COUNT 7

enum {
    IDM_NEW_PAGE    = 2000,
    IDM_IMPORT_JSON = 2001,
    IDM_EXPORT_JSON = 2002,
    IDM_EXPORT_HTML = 2006,
    IDM_IMPORT_TEXT = 2007,
    IDM_IMPORT_OBSIDIAN = 2042,
    IDM_IMPORT_CSV      = 2096,
    IDM_INSERT_TEXT = 2016,
    IDM_EDIT_GREP   = 2043,
    IDM_PROJ_NEW    = 2044,
    IDM_PROJ_NEW_VAULT = 2089,
    IDM_PROJ_ADD    = 2045,
    IDM_PROJ_REMOVE = 2046,
    IDM_DB_RESTORE_REV = 2047,
    IDM_DB_RESTORE_EXT = 2090,
    IDM_TRAY_SNIP      = 2091,
    IDM_HK_SCRAP       = 2092,
    IDM_HK_PAD         = 2093,
    IDM_HK_HELP        = 2094,
    IDM_HK_SNIP        = 2095,
    IDM_DB_RESTORE_ALL = 2048,
    IDM_DB_BACKUP   = 2049,
    IDM_DB_COMPACT  = 2097,
    IDM_EXPORT_TEXTPACK = 2098,
    IDM_IMPORT_TEXTPACK = 2099,
    IDM_CTX_TEXTPACK    = 2100,
    IDM_EMPTY_TRASH     = 2101,
    IDM_CONV_TO_MD  = 2050,
    IDM_CONV_TO_CS  = 2051,
    IDM_OPEN_EXT_ED = 2017,
    IDM_SET_EXT_ED  = 2018,
    IDM_CLR_EXT_ED  = 2019,
    IDM_OPEN_FILER  = 2052,
    IDM_SET_EXT_FILER = 2053,
    IDM_CLR_EXT_FILER = 2054,
    IDM_SET_EXT_VIEWER = 2300,
    IDM_CLR_EXT_VIEWER = 2301,
    IDM_SRCH_HIST_BASE     = 2400,
    IDM_SRCH_HIST_DEL_BASE = 2430,
    IDM_SRCH_HIST_CLEAR    = 2460,
    IDM_VIEW_CALENDAR      = 2461,
    IDM_CAL_NEW_HERE       = 2462,
    IDM_CAL_ADD_SCHED      = 2463,
    IDM_CAL_ADD_DEAD       = 2464,
    IDM_CAL_ADD_TODO       = 2465,
    IDM_CAL_TOGGLE_DONE    = 2466,
    IDM_PROJ_REASSIGN_DATES = 2467,
    IDM_CTX_IMG_DEL_REF     = 2468,
    IDM_CTX_IMG_DEL_FILE    = 2469,
    IDM_PROJ_CLEAN_UNUSED_IMAGES = 2470,
    IDM_LANG_JA            = 2471,
    IDM_LANG_EN            = 2472,
    IDM_HELP_ABOUT         = 2473,
    IDM_VIEW_RIGHTBAR      = 2474,
    IDM_TBL_INS_2X3        = 2475,
    IDM_TBL_INS_3X3        = 2476,
    IDM_TBL_INS_4X4        = 2477,
    IDM_TBL_FORMAT         = 2478,
    IDM_TBL_ADD_ROW        = 2479,
    IDM_TBL_ADD_COL        = 2480,
    IDM_TBL_PASTE_TSV      = 2481,
    IDM_HELP_HTML          = 2482,
    IDM_VIEW_HOME_HOWM     = 2483,
    IDM_CAL_DAY_BASE       = 2500,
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
    IDM_THEME_BASE    = 2200,
    IDM_VIEW_HOMELIST = 2078,
    IDM_DUPLICATE_PAGE = 2079,
    IDM_CTX_DUP        = 2080,
    IDM_HELP_OPEN_PROJ = 2081,
    IDM_NEW_EXT_ED     = 2082,
    IDM_EDIT_LINE_UP   = 2083,
    IDM_EDIT_LINE_DOWN = 2084,
    IDM_ATTACH_FILE    = 2085,
    IDM_MOVE_TO_PROJ   = 2086,
    IDM_VIEW_BEVEL     = 2087,
    IDM_EDIT_REDO      = 2088,
    IDM_MOVE_PROJ_BASE = 2100,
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
    IDM_VIEW_PREV_PAGE = 2190,
    IDM_VIEW_NEXT_PAGE = 2191,
    IDM_SEARCH_CREATE  = 2192,
    IDM_SETTINGS_DLG   = 2193,
    IDM_EXPORT_PDF     = 2194,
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
#define UNDO_MAX      64

typedef struct UndoSnap {
    wchar_t *text;
    DWORD    s;
    DWORD    e;
    DWORD    tick;
} UndoSnap;

typedef struct ProjectEntry {
    wchar_t name[64];
    wchar_t dir[MAX_PATH * 2];
} ProjectEntry;

typedef struct App {
    HWND        hwnd;
    HWND        h_proj, h_tree_btn, h_home, h_back, h_fwd, h_srch, h_srch_clr, h_srch_hist, h_sort, h_list_btn, h_cal_btn, h_new, h_img, h_grep, h_filer, h_howm, h_clip_btn, h_pad_btn, h_view, h_pin, h_theme, h_help_btn, h_tools_btn, h_set_btn, h_fmt_more, h_status;
    HWND        h_tt;
    HWND        h_tree;
    HIMAGELIST  h_tree_iml;
    int         tree_initialized;
    HWND        h_fmt[FMT_BTN_COUNT];
    HWND        h_read_btn[READ_BTN_COUNT];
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
    HWND        h_howm_chk_top;
    HWND        h_howm_btn_done;
    HWND        h_howm_btn_ref;
    HWND        h_howm_stat;
    int         howm_topmost;
    int         howm_open;
    int         howm_x, howm_y, howm_w, howm_h;
    HWND        h_help_wnd;
    HWND        h_help_edit;
    WNDPROC     orig_help_edit_proc;
    int         help_standalone;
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
    int         home_list_mode;  /* 0=Card Grid, 1=Title List, 2=Month Calendar */
    int         cal_year;        /* Monthly calendar displayed year */
    int         cal_month;       /* Monthly calendar displayed month (1..12) */
    int         cal_schedule_only; /* 1=show only howm schedules/TODOs on calendar */
    int         cur_page;        /* Active page index when on_home==0 */
    int         view_mode;       /* VIEW_SPLIT / VIEW_EDIT / VIEW_READ */
    int         sort_mode;
    int         theme_id;
    int         dark_mode;
    int         bevel_style;
    int         ui_lang;         /* 0=Japanese, 1=English */
    int         fmt_syntax;      /* 0=Markdown, 1=Cosense */
    int         show_tree;       /* 1=left tree pane visible, 0=hidden */
    int         show_right_sidebar; /* 1=right sidebar (mini calendar + vertical 2-hop) */
    int         tree_w;          /* left tree pane width */
    int         in_tree_rebuild;
    int         clip_watch;      /* 1=auto-scrap clipboard on Ctrl+C in other apps */
    DWORD       last_clip_seq;
    int         tray_minimize;   /* 1=close button minimizes to tray */
    int         search_enter_create; /* 1=Enter in search box creates new page when no match */
    int         force_exit;
    int         tray_added;
    HWND        h_pad_wnd, h_pad_prev, h_pad_next, h_pad_new, h_pad_drop, h_pad_top, h_pad_stat, h_pad_edit;
    HWND        h_pad_col, h_pad_alp, h_pad_cls, h_pad_srch_btn, h_pad_sort, h_pad_srch_edit, h_pad_srch_clr, h_pad_srch_hist, h_pad_tt;
    int         pad_color;      /* 0..5 sticky note color palette */
    int         pad_alpha;      /* 0=100%, 1=93%, 2=82% */
    int         pad_x, pad_y, pad_w, pad_h;
    HBRUSH      hbr_pad_hdr;
    HBRUSH      hbr_pad_body;
    HBRUSH      hbr_pad_bg;
    WNDPROC     orig_pad_edit_proc;
    int         pad_topmost;
    int         pad_minimal;     /* 1=pinned desktop sticky look (hide header buttons) */
    int         pad_howm_split;  /* 1=split bottom half to show howm reminders */
    RECT        pad_howm_rc;
    RECT        pad_howm_all_rc;
    CsReminder  pad_howm_items[64];
    int         pad_howm_cnt;
    int         pad_howm_scroll;
    int         pad_edit_mode;   /* 0=rendered preview, 1=plain text edit */
    int         pad_sort;        /* 0=updated,1=created,2=title,3=links,4=recent */
    int         pad_srch_open;
    wchar_t     pad_query[256];
    int         pad_scroll;
    int         pad_content_h;
    int         pad_sb_drag;
    int         pad_sb_drag_y0;
    int         pad_sb_scroll0;
    RECT        pad_sb_rc;
    RECT        pad_sb_thumb_rc;
    CsHitList   pad_hits;
    int         pad_is_new;
    int         pad_pos;
    int        *pad_order;
    int         pad_order_cnt;
    int         dirty;
    wchar_t     ext_editor[MAX_PATH * 2];
    wchar_t     ext_filer[MAX_PATH * 2];
    wchar_t     ext_viewer[MAX_PATH * 2];
    wchar_t     susie_dir[MAX_PATH * 2];
    wchar_t     dll_dir[MAX_PATH * 2];
    wchar_t     hk_scrap[32];
    wchar_t     hk_pad[32];
    wchar_t     hk_help[32];
    wchar_t     hk_snip[32];
    FILETIME    cur_file_mtime;

    /* Filtered card list for Home */
    int        *query_idx;
    int         query_cnt;
    int         query_cap;
    wchar_t     query_text[256];
    wchar_t     filter_hist[MAX_FILTER_HIST][256];
    int         filter_hist_cnt;

    /* Navigation history */
    int         hist[128];
    int         hist_cnt;
    int         hist_pos;

    /* Active page hops & live preview buffer */
    CsHopResult hops;
    wchar_t    *live_text;

    /* Layout rects & scroll offsets */
    RECT        rc_home_howm;
    RECT        home_howm_item_rc[5];
    RECT        home_howm_all_rc;
    RECT        home_howm_hide_rc;
    CsReminder  home_howm_items[5];
    int         home_howm_cnt;
    int         home_howm_show;
    RECT        rc_grid;
    RECT        rc_preview;
    RECT        rc_imgstrip;
    RECT        rc_attstrip;
    RECT        rc_minical;
    RECT        rc_hops;
    int         grid_scroll;
    int         grid_content_h;
    int         prev_scroll;
    int         prev_content_h;
    int         prev_sb_drag;
    int         hops_scroll;
    int         hops_content_h;
    int         hops_sb_drag;

    /* Hit test caches & hover */
    CsHitList   grid_hits;
    CsHitList   prev_hits;
    CsHitList   imgstrip_hits;
    CsHitList   attstrip_hits;
    CsHitList   minical_hits;
    CsHitList   hops_hits;
    int         grid_hover_page;
    int         hops_hover_hit;

    /* Autocomplete popup state */
    int         ac_open;
    int         ac_bracket_pos;  /* Char offset of '[' in editor */

    /* Custom Undo/Redo stack (immune to RichEdit WYSIWYG style formatting) */
    UndoSnap    undo_buf[UNDO_MAX];
    int         undo_cnt;
    int         undo_pos;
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
    g_app.theme_id  = (int)GetPrivateProfileIntW(L"hopnote", L"ThemeId",
                                                 g_app.dark_mode ? CS_THEME_DARK : CS_THEME_LIGHT, ini);
    if (g_app.theme_id < 0 || g_app.theme_id >= CS_THEME_COUNT) g_app.theme_id = CS_THEME_LIGHT;
    g_app.bevel_style = GetPrivateProfileIntW(L"hopnote", L"BevelStyle", 0, ini) ? 1 : 0;
    g_app.ui_lang = GetPrivateProfileIntW(L"hopnote", L"UiLang", 0, ini) ? 1 : 0;
    g_app.view_mode = (int)GetPrivateProfileIntW(L"hopnote", L"ViewMode", VIEW_READ, ini);
    if (g_app.view_mode < 0 || g_app.view_mode > 2) g_app.view_mode = VIEW_READ;
    g_app.sort_mode = (int)GetPrivateProfileIntW(L"hopnote", L"SortMode", CS_SORT_UPDATED, ini);
    if (g_app.sort_mode < 0 || g_app.sort_mode > 4) g_app.sort_mode = CS_SORT_UPDATED;
    g_app.home_list_mode = (int)GetPrivateProfileIntW(L"hopnote", L"HomeListMode", 0, ini);
    if (g_app.home_list_mode < 0 || g_app.home_list_mode > 2) g_app.home_list_mode = 0;
    g_app.cal_schedule_only = GetPrivateProfileIntW(L"hopnote", L"CalScheduleOnly", 0, ini) ? 1 : 0;
    g_app.store.default_ext = (int)GetPrivateProfileIntW(L"hopnote", L"DefaultExt", CS_EXT_MD, ini);
    if (g_app.store.default_ext < 0 || g_app.store.default_ext > 2) g_app.store.default_ext = CS_EXT_MD;
    g_app.fmt_syntax = (int)GetPrivateProfileIntW(L"hopnote", L"FmtSyntax",
                                                  (g_app.store.default_ext == CS_EXT_MD) ? 0 : 1, ini) ? 1 : 0;
    g_app.show_tree = GetPrivateProfileIntW(L"hopnote", L"ShowTree", 1, ini) ? 1 : 0;
    g_app.show_right_sidebar = GetPrivateProfileIntW(L"hopnote", L"ShowRightSidebar", 1, ini) ? 1 : 0;
    g_app.tree_w = (int)GetPrivateProfileIntW(L"hopnote", L"TreeWidth", 220, ini);
    if (g_app.tree_w < 140 || g_app.tree_w > 500) g_app.tree_w = 220;
    g_app.tray_minimize = GetPrivateProfileIntW(L"hopnote", L"TrayMinimize", 1, ini) ? 1 : 0;
    g_app.search_enter_create = GetPrivateProfileIntW(L"hopnote", L"SearchEnterCreate", 0, ini) ? 1 : 0;
    g_app.pad_topmost = GetPrivateProfileIntW(L"hopnote", L"PadTopmost", 1, ini) ? 1 : 0;
    g_app.pad_howm_split = GetPrivateProfileIntW(L"hopnote", L"PadHowmSplit", 0, ini) ? 1 : 0;
    g_app.pad_color   = GetPrivateProfileIntW(L"hopnote", L"PadColor", 0, ini);
    if (g_app.pad_color < 0 || g_app.pad_color > 5) g_app.pad_color = 0;
    g_app.pad_alpha   = GetPrivateProfileIntW(L"hopnote", L"PadAlpha", 1, ini);
    if (g_app.pad_alpha < 0 || g_app.pad_alpha > 2) g_app.pad_alpha = 1;
    g_app.pad_sort    = GetPrivateProfileIntW(L"hopnote", L"PadSort", CS_SORT_UPDATED, ini);
    if (g_app.pad_sort < 0 || g_app.pad_sort > 5) g_app.pad_sort = CS_SORT_UPDATED;
    g_app.pad_x       = GetPrivateProfileIntW(L"hopnote", L"PadX", -99999, ini);
    g_app.pad_y       = GetPrivateProfileIntW(L"hopnote", L"PadY", -99999, ini);
    g_app.pad_w       = GetPrivateProfileIntW(L"hopnote", L"PadW", 340, ini);
    g_app.pad_h       = GetPrivateProfileIntW(L"hopnote", L"PadH", 380, ini);
    if (g_app.pad_w < 220) g_app.pad_w = 340;
    if (g_app.pad_h < 180) g_app.pad_h = 380;
    g_app.howm_topmost = GetPrivateProfileIntW(L"hopnote", L"HowmTopmost", 0, ini) ? 1 : 0;
    g_app.howm_open    = GetPrivateProfileIntW(L"hopnote", L"HowmOpen", 0, ini) ? 1 : 0;
    g_app.howm_x       = GetPrivateProfileIntW(L"hopnote", L"HowmX", -99999, ini);
    g_app.howm_y       = GetPrivateProfileIntW(L"hopnote", L"HowmY", -99999, ini);
    g_app.howm_w       = GetPrivateProfileIntW(L"hopnote", L"HowmW", 780, ini);
    g_app.howm_h       = GetPrivateProfileIntW(L"hopnote", L"HowmH", 480, ini);
    if (g_app.howm_w < 360) g_app.howm_w = 780;
    if (g_app.howm_h < 220) g_app.howm_h = 480;

    raw[0] = L'\0';
    GetPrivateProfileStringW(L"hopnote", L"NotesDir", L"", raw, MAX_PATH * 2, ini);
    if (!raw[0]) {
        wchar_t proj_root[MAX_PATH * 2];
        _snwprintf(proj_root, MAX_PATH * 2 - 1, L"%ls\\projects", dir);
        proj_root[MAX_PATH * 2 - 1] = L'\0';
        CreateDirectoryW(proj_root, NULL);
        _snwprintf(notes_dir, cap - 1, L"%ls\\projects\\draft", dir);
        notes_dir[cap - 1] = L'\0';
    } else {
        from_portable_path(dir, raw, notes_dir, cap);
    }
    GetPrivateProfileStringW(L"hopnote", L"ExternalEditor", L"", g_app.ext_editor, MAX_PATH * 2, ini);
    GetPrivateProfileStringW(L"hopnote", L"ExternalFiler",  L"", g_app.ext_filer,  MAX_PATH * 2, ini);
    GetPrivateProfileStringW(L"hopnote", L"ExternalViewer", L"", g_app.ext_viewer, MAX_PATH * 2, ini);
    raw[0] = L'\0';
    GetPrivateProfileStringW(L"hopnote", L"SusiePluginDir", L"", raw, MAX_PATH * 2, ini);
    from_portable_path(dir, raw, g_app.susie_dir, MAX_PATH * 2);
    raw[0] = L'\0';
    GetPrivateProfileStringW(L"hopnote", L"ExtDllDir", L"", raw, MAX_PATH * 2, ini);
    from_portable_path(dir, raw, g_app.dll_dir, MAX_PATH * 2);

    GetPrivateProfileStringW(L"hopnote", L"HotkeyScrap",   L"Ctrl+Alt+V", g_app.hk_scrap, 32, ini);
    GetPrivateProfileStringW(L"hopnote", L"HotkeyPad",     L"Ctrl+Alt+S", g_app.hk_pad,   32, ini);
    GetPrivateProfileStringW(L"hopnote", L"HotkeyHelp",    L"Ctrl+Alt+H", g_app.hk_help,  32, ini);
    GetPrivateProfileStringW(L"hopnote", L"HotkeySnippet", L"Ctrl+Alt+I", g_app.hk_snip,  32, ini);

    {
        int n = (int)GetPrivateProfileIntW(L"hopnote", L"FilterHistCount", 0, ini);
        int i;
        if (n < 0) n = 0;
        if (n > MAX_FILTER_HIST) n = MAX_FILTER_HIST;
        g_app.filter_hist_cnt = 0;
        for (i = 0; i < n; i++) {
            wchar_t key[32], buf[256];
            _snwprintf(key, 31, L"FilterHist%d", i);
            key[31] = L'\0';
            buf[0] = L'\0';
            GetPrivateProfileStringW(L"hopnote", key, L"", buf, 256, ini);
            if (buf[0]) {
                wcsncpy(g_app.filter_hist[g_app.filter_hist_cnt], buf, 255);
                g_app.filter_hist[g_app.filter_hist_cnt][255] = L'\0';
                g_app.filter_hist_cnt++;
            }
        }
    }
}

static void save_ini(void)
{
    wchar_t ini[MAX_PATH * 2], exe_dir[MAX_PATH * 2], rel[MAX_PATH * 2], num[16], key[32];
    int i;
    get_ini_path(ini, MAX_PATH * 2);
    get_exe_dir(exe_dir, MAX_PATH * 2);
    WritePrivateProfileStringW(L"hopnote", L"DarkMode", g_app.dark_mode ? L"1" : L"0", ini);
    _snwprintf(num, 15, L"%d", g_app.theme_id);
    WritePrivateProfileStringW(L"hopnote", L"ThemeId", num, ini);
    WritePrivateProfileStringW(L"hopnote", L"BevelStyle", g_app.bevel_style ? L"1" : L"0", ini);
    WritePrivateProfileStringW(L"hopnote", L"UiLang", g_app.ui_lang ? L"1" : L"0", ini);
    _snwprintf(num, 15, L"%d", g_app.view_mode);
    WritePrivateProfileStringW(L"hopnote", L"ViewMode", num, ini);
    _snwprintf(num, 15, L"%d", g_app.sort_mode);
    WritePrivateProfileStringW(L"hopnote", L"SortMode", num, ini);
    _snwprintf(num, 15, L"%d", g_app.home_list_mode);
    WritePrivateProfileStringW(L"hopnote", L"HomeListMode", num, ini);
    WritePrivateProfileStringW(L"hopnote", L"CalScheduleOnly", g_app.cal_schedule_only ? L"1" : L"0", ini);
    _snwprintf(num, 15, L"%d", g_app.store.default_ext);
    WritePrivateProfileStringW(L"hopnote", L"DefaultExt", num, ini);
    WritePrivateProfileStringW(L"hopnote", L"FmtSyntax", g_app.fmt_syntax ? L"1" : L"0", ini);
    WritePrivateProfileStringW(L"hopnote", L"ShowTree",  g_app.show_tree  ? L"1" : L"0", ini);
    WritePrivateProfileStringW(L"hopnote", L"ShowRightSidebar", g_app.show_right_sidebar ? L"1" : L"0", ini);
    _snwprintf(num, 15, L"%d", g_app.tree_w);
    WritePrivateProfileStringW(L"hopnote", L"TreeWidth", num, ini);
    WritePrivateProfileStringW(L"hopnote", L"TrayMinimize", g_app.tray_minimize ? L"1" : L"0", ini);
    WritePrivateProfileStringW(L"hopnote", L"SearchEnterCreate", g_app.search_enter_create ? L"1" : L"0", ini);
    WritePrivateProfileStringW(L"hopnote", L"PadTopmost",   g_app.pad_topmost   ? L"1" : L"0", ini);
    WritePrivateProfileStringW(L"hopnote", L"PadHowmSplit", g_app.pad_howm_split ? L"1" : L"0", ini);
    {
        wchar_t pb[32];
        _snwprintf(pb, 31, L"%d", g_app.pad_color); WritePrivateProfileStringW(L"hopnote", L"PadColor", pb, ini);
        _snwprintf(pb, 31, L"%d", g_app.pad_alpha); WritePrivateProfileStringW(L"hopnote", L"PadAlpha", pb, ini);
        _snwprintf(pb, 31, L"%d", g_app.pad_sort);  WritePrivateProfileStringW(L"hopnote", L"PadSort",  pb, ini);
        if (g_app.pad_x > -90000 && g_app.pad_y > -90000) {
            _snwprintf(pb, 31, L"%d", g_app.pad_x); WritePrivateProfileStringW(L"hopnote", L"PadX", pb, ini);
            _snwprintf(pb, 31, L"%d", g_app.pad_y); WritePrivateProfileStringW(L"hopnote", L"PadY", pb, ini);
        }
        _snwprintf(pb, 31, L"%d", g_app.pad_w); WritePrivateProfileStringW(L"hopnote", L"PadW", pb, ini);
        _snwprintf(pb, 31, L"%d", g_app.pad_h); WritePrivateProfileStringW(L"hopnote", L"PadH", pb, ini);
        WritePrivateProfileStringW(L"hopnote", L"HowmTopmost", g_app.howm_topmost ? L"1" : L"0", ini);
        WritePrivateProfileStringW(L"hopnote", L"HowmOpen",    g_app.howm_open    ? L"1" : L"0", ini);
        if (g_app.howm_x > -90000 && g_app.howm_y > -90000) {
            _snwprintf(pb, 31, L"%d", g_app.howm_x); WritePrivateProfileStringW(L"hopnote", L"HowmX", pb, ini);
            _snwprintf(pb, 31, L"%d", g_app.howm_y); WritePrivateProfileStringW(L"hopnote", L"HowmY", pb, ini);
        }
        _snwprintf(pb, 31, L"%d", g_app.howm_w); WritePrivateProfileStringW(L"hopnote", L"HowmW", pb, ini);
        _snwprintf(pb, 31, L"%d", g_app.howm_h); WritePrivateProfileStringW(L"hopnote", L"HowmH", pb, ini);
    }
    to_portable_path(exe_dir, g_app.store.notes_dir, rel, MAX_PATH * 2);
    WritePrivateProfileStringW(L"hopnote", L"NotesDir", rel, ini);
    WritePrivateProfileStringW(L"hopnote", L"ExternalEditor", g_app.ext_editor, ini);
    WritePrivateProfileStringW(L"hopnote", L"ExternalFiler",  g_app.ext_filer,  ini);
    WritePrivateProfileStringW(L"hopnote", L"ExternalViewer", g_app.ext_viewer, ini);
    to_portable_path(exe_dir, g_app.susie_dir, rel, MAX_PATH * 2);
    WritePrivateProfileStringW(L"hopnote", L"SusiePluginDir", rel, ini);
    to_portable_path(exe_dir, g_app.dll_dir, rel, MAX_PATH * 2);
    WritePrivateProfileStringW(L"hopnote", L"ExtDllDir", rel, ini);
    WritePrivateProfileStringW(L"hopnote", L"HotkeyScrap",   g_app.hk_scrap, ini);
    WritePrivateProfileStringW(L"hopnote", L"HotkeyPad",     g_app.hk_pad,   ini);
    WritePrivateProfileStringW(L"hopnote", L"HotkeyHelp",    g_app.hk_help,  ini);
    WritePrivateProfileStringW(L"hopnote", L"HotkeySnippet", g_app.hk_snip,  ini);
    _snwprintf(num, 15, L"%d", g_app.proj_cnt);
    WritePrivateProfileStringW(L"hopnote", L"ProjectCount", num, ini);
    for (i = 0; i < g_app.proj_cnt; i++) {
        _snwprintf(key, 31, L"Project%d", i);
        key[31] = L'\0';
        to_portable_path(exe_dir, g_app.projects[i].dir, rel, MAX_PATH * 2);
        WritePrivateProfileStringW(L"hopnote", key, rel, ini);
    }
    _snwprintf(num, 15, L"%d", g_app.filter_hist_cnt);
    WritePrivateProfileStringW(L"hopnote", L"FilterHistCount", num, ini);
    for (i = 0; i < MAX_FILTER_HIST; i++) {
        _snwprintf(key, 31, L"FilterHist%d", i);
        key[31] = L'\0';
        if (i < g_app.filter_hist_cnt)
            WritePrivateProfileStringW(L"hopnote", key, g_app.filter_hist[i], ini);
        else
            WritePrivateProfileStringW(L"hopnote", key, NULL, ini);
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

static void load_project_home_howm(void)
{
    wchar_t ini[MAX_PATH * 2], exe_dir[MAX_PATH * 2], key[MAX_PATH * 2];
    get_ini_path(ini, MAX_PATH * 2);
    get_exe_dir(exe_dir, MAX_PATH * 2);
    to_portable_path(exe_dir, g_app.store.notes_dir, key, MAX_PATH * 2);
    g_app.home_howm_show = GetPrivateProfileIntW(L"howm_home", key, 1, ini) ? 1 : 0;
}

static void save_project_home_howm(void)
{
    wchar_t ini[MAX_PATH * 2], exe_dir[MAX_PATH * 2], key[MAX_PATH * 2];
    get_ini_path(ini, MAX_PATH * 2);
    get_exe_dir(exe_dir, MAX_PATH * 2);
    to_portable_path(exe_dir, g_app.store.notes_dir, key, MAX_PATH * 2);
    WritePrivateProfileStringW(L"howm_home", key, g_app.home_howm_show ? L"1" : L"0", ini);
}

static void refresh_home_howm(void)
{
    g_app.home_howm_cnt = cs_store_collect_reminders(&g_app.store, 0, g_app.home_howm_items, 5);
    g_app.pad_howm_cnt  = cs_store_collect_reminders(&g_app.store, 0, g_app.pad_howm_items, 64);
    if (g_app.pad_howm_scroll < 0) g_app.pad_howm_scroll = 0;
    if (g_app.h_pad_wnd && IsWindowVisible(g_app.h_pad_wnd) && g_app.pad_howm_split)
        InvalidateRect(g_app.h_pad_wnd, &g_app.pad_howm_rc, FALSE);
}

/* -------------------------------------------------------------------------
 * Forward declarations
 * ------------------------------------------------------------------------- */
static void layout_controls(void);
static void update_toolbar_labels(void);
static void refresh_query(void);
static void open_page_by_index(int idx, int push_hist);
static void open_page_in_external_editor(int page_idx);
static void open_page_by_title(const wchar_t *title, int push_hist);
static void show_home(void);
static void flush_current_page(void);
static void ac_close(void);
static void apply_wysiwyg_styles(void);
static void undo_clear(void);
static void undo_push(const wchar_t *txt, DWORD s, DWORD e, int allow_coalesce);
static void editor_do_undo(void);
static void editor_do_redo(void);
static void grep_run_search(void);
static void show_grep_window(void);
static void show_howm_window(void);
static void howm_refresh(void);
static void do_insert_howm_reminder(void);
static void do_insert_howm_kind(wchar_t kind);
static void show_fmt_howm_menu(void);
static void show_snippets_popup(int for_external);
static void editor_wrap_selection(const wchar_t *pre, const wchar_t *suf, const wchar_t *placeholder);
static void show_fmt_tag_menu(void);
static void register_all_hotkeys(HWND hwnd);
static void unregister_all_hotkeys(HWND hwnd);
static void do_edit_hotkey(int which);
static void show_cheatsheet_window(void);
static void create_new_page_external_prompt(void);
static void duplicate_page_by_index(int src_idx);
static void move_page_to_project_idx(int page_idx, int proj_idx);
static void append_move_to_project_submenu(HMENU parent);
static void do_attach_file_dialog(void);
static int  resolve_ext_editor_target_page(void);
static void refresh_tree(void);
static void add_toolbar_tooltip(HWND hTT, HWND hOwner, HWND hCtrl, const wchar_t *text);
static void filter_hist_add(const wchar_t *raw_q);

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
    _snwprintf(def_dir, MAX_PATH * 2 - 1, L"%ls\\projects\\draft", exe_dir);
    def_dir[MAX_PATH * 2 - 1] = L'\0';
    add_project_entry(def_dir);

    /* Legacy <exe_dir>\notes\ only if it already exists on disk */
    {
        wchar_t legacy[MAX_PATH * 2];
        DWORD attr;
        _snwprintf(legacy, MAX_PATH * 2 - 1, L"%ls\\notes", exe_dir);
        legacy[MAX_PATH * 2 - 1] = L'\0';
        attr = GetFileAttributesW(legacy);
        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
            add_project_entry(legacy);
    }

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

static int prompt_text_dialog_ex(HWND owner, const wchar_t *title, const wchar_t *label, wchar_t *out, size_t cap, int is_password, int prefill);
static int prompt_text_dialog(HWND owner, const wchar_t *title, const wchar_t *label, wchar_t *out, size_t cap);

static void switch_project(const wchar_t *dir)
{
    wchar_t norm[MAX_PATH * 2];
    int def_ext;
    if (!dir || !dir[0]) return;
    normalize_dir_path(dir, norm, MAX_PATH * 2);
    if (_wcsicmp(norm, g_app.store.notes_dir) == 0) return;

    if (hn_vault_exists(norm)) {
        wchar_t pw[256] = L"";
        CsStore tmp;
        memset(&tmp, 0, sizeof(tmp));
        if (!prompt_text_dialog_ex(g_app.hwnd,
                                   L"\u6697\u53F7\u5316\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u306E\u30ED\u30C3\u30AF\u89E3\u9664",
                                   L"\u30DE\u30B9\u30BF\u30FC\u30D1\u30B9\u30EF\u30FC\u30C9\u3092\u5165\u529B:",
                                   pw, 256, 1, 0)) {
            refresh_project_combo();
            return;
        }
        tmp.default_ext = g_app.store.default_ext;
        if (!hn_vault_open(&tmp, norm, pw)) {
            SecureZeroMemory(pw, sizeof(pw));
            cs_store_free(&tmp);
            MessageBoxW(g_app.hwnd,
                        L"\u30D1\u30B9\u30EF\u30FC\u30C9\u304C\u9055\u3046\u304B\u3001\u6697\u53F7\u5316\u30D5\u30A1\u30A4\u30EB (_vault.hnv) \u3092\u5FA9\u53F7\u3067\u304D\u307E\u305B\u3093\u3067\u3057\u305F\u3002",
                        APP_TITLE, MB_OK | MB_ICONWARNING);
            refresh_project_combo();
            return;
        }
        SecureZeroMemory(pw, sizeof(pw));
        flush_current_page();
        db_cache_close(&g_app.db);
        cs_store_free(&g_app.store);
        g_app.store = tmp;
        g_app.hist_cnt = 0;
        g_app.hist_pos = -1;
        g_app.cur_page = -1;
        g_app.dirty = 0;
        add_project_entry(norm);
        refresh_project_combo();
        load_project_home_howm();
        show_home();
        if (g_app.h_grep_wnd && IsWindowVisible(g_app.h_grep_wnd))
            grep_run_search();
        if (g_app.h_howm_wnd && IsWindowVisible(g_app.h_howm_wnd))
            howm_refresh();
        refresh_tree();
        return;
    }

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
    load_project_home_howm();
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

static int prompt_text_dialog_ex(HWND owner, const wchar_t *title, const wchar_t *label, wchar_t *out, size_t cap, int is_password, int prefill)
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
    if (!prefill) out[0] = L'\0';

    hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"HopNotePromptClass", title,
                           WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           wx, wy, 360, 135, owner, NULL, hi, NULL);
    if (!hDlg) return 0;
    SetWindowLongPtrW(hDlg, GWLP_USERDATA, (LONG_PTR)&ps);

    hLbl    = CreateWindowW(L"STATIC", label, WS_CHILD | WS_VISIBLE, 14, 12, 326, 20, hDlg, NULL, hi, NULL);
    hEdit   = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", prefill ? out : L"",
                              WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | (is_password ? ES_PASSWORD : 0),
                              14, 34, 326, 24, hDlg, (HMENU)101, hi, NULL);
    hOk     = CreateWindowW(L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 174, 68, 78, 26, hDlg, (HMENU)IDOK, hi, NULL);
    hCancel = CreateWindowW(L"BUTTON", L"\u30AD\u30E3\u30F3\u30BB\u30EB", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 260, 68, 80, 26, hDlg, (HMENU)IDCANCEL, hi, NULL);
    ps.h_edit = hEdit;

    SendMessageW(hLbl,    WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hEdit,   WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hOk,     WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hCancel, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);

    if (owner) EnableWindow(owner, FALSE);
    SetFocus(hEdit);
    if (prefill) SendMessageW(hEdit, EM_SETSEL, 0, -1);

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
    return ps.ok && out[0] != L'\0';
}

static int prompt_text_dialog(HWND owner, const wchar_t *title, const wchar_t *label, wchar_t *out, size_t cap)
{
    return prompt_text_dialog_ex(owner, title, label, out, cap, 0, 0);
}

static void do_create_vault_project(void)
{
    wchar_t name[64] = L"secret";
    wchar_t clean[64], exe_dir[MAX_PATH * 2], proj_root[MAX_PATH * 2], target[MAX_PATH * 2];
    wchar_t pw1[256] = L"", pw2[256] = L"";
    size_t i, o = 0;

    if (!prompt_text_dialog_ex(g_app.hwnd,
                               L"\u6697\u53F7\u5316\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u4F5C\u6210 (\u5E73\u6587\u306A\u3057)",
                               L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u540D (projects/ \u5185\u306B _vault.hnv \u3092\u4F5C\u6210):",
                               name, 64, 0, 1))
        return;

    for (i = 0; name[i] && o + 1 < 64; i++) {
        wchar_t c = name[i];
        if (c < 0x20 || c == L'\\' || c == L'/' || c == L':' || c == L'*' ||
            c == L'?' || c == L'"' || c == L'<' || c == L'>' || c == L'|')
            continue;
        clean[o++] = c;
    }
    clean[o] = L'\0';
    if (!clean[0]) return;

    if (!prompt_text_dialog_ex(g_app.hwnd,
                               L"\u30DE\u30B9\u30BF\u30FC\u30D1\u30B9\u30EF\u30FC\u30C9\u8A2D\u5B9A",
                               L"\u6697\u53F7\u5316\u30D1\u30B9\u30EF\u30FC\u30C9 (\u5FD8\u308C\u308B\u3068\u5FA9\u53F7\u4E0D\u53EF):",
                               pw1, 256, 1, 0))
        return;
    if (!prompt_text_dialog_ex(g_app.hwnd,
                               L"\u30DE\u30B9\u30BF\u30FC\u30D1\u30B9\u30EF\u30FC\u30C9\u78BA\u8A8D",
                               L"\u78BA\u8A8D\u306E\u305F\u3081\u3082\u3046\u4E00\u5EA6\u5165\u529B:",
                               pw2, 256, 1, 0)) {
        SecureZeroMemory(pw1, sizeof(pw1));
        return;
    }
    if (wcscmp(pw1, pw2) != 0) {
        SecureZeroMemory(pw1, sizeof(pw1));
        SecureZeroMemory(pw2, sizeof(pw2));
        MessageBoxW(g_app.hwnd, L"\u30D1\u30B9\u30EF\u30FC\u30C9\u304C\u4E00\u81F4\u3057\u307E\u305B\u3093\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        return;
    }
    SecureZeroMemory(pw2, sizeof(pw2));

    get_exe_dir(exe_dir, MAX_PATH * 2);
    _snwprintf(proj_root, MAX_PATH * 2 - 1, L"%ls\\projects", exe_dir);
    proj_root[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(proj_root, NULL);
    _snwprintf(target, MAX_PATH * 2 - 1, L"%ls\\%ls", proj_root, clean);
    target[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(target, NULL);

    if (hn_vault_exists(target)) {
        SecureZeroMemory(pw1, sizeof(pw1));
        MessageBoxW(g_app.hwnd, L"\u305D\u306E\u30D5\u30A9\u30EB\u30C0\u306B\u306F\u3059\u3067\u306B _vault.hnv \u304C\u5B58\u5728\u3057\u307E\u3059\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        return;
    }

    flush_current_page();
    db_cache_close(&g_app.db);
    {
        int def_ext = g_app.store.default_ext;
        CsStore ns;
        memset(&ns, 0, sizeof(ns));
        ns.default_ext = def_ext;
        if (hn_vault_create(&ns, target, pw1)) {
            cs_store_free(&g_app.store);
            g_app.store = ns;
            g_app.hist_cnt = 0;
            g_app.hist_pos = -1;
            g_app.cur_page = -1;
            g_app.dirty = 0;
            add_project_entry(target);
            refresh_project_combo();
            show_home();
            refresh_tree();
            MessageBoxW(g_app.hwnd,
                        L"\u6697\u53F7\u5316\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8 (AES-256-GCM / \u5E73\u6587\u4FDD\u5B58\u306A\u3057) \u3092\u4F5C\u6210\u3057\u307E\u3057\u305F\u3002",
                        APP_TITLE, MB_OK | MB_ICONINFORMATION);
        } else {
            cs_store_free(&ns);
            MessageBoxW(g_app.hwnd, L"\u6697\u53F7\u5316\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u306E\u4F5C\u6210\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        }
    }
    SecureZeroMemory(pw1, sizeof(pw1));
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
    int       *vis_map;
    int        vis_cnt;
    int        is_ext_mode;
    int64_t    chosen_id;
    HWND       h_filter;
    HWND       h_list;
} RevDlgState;

static int rev_wcsistr(const wchar_t *hay, const wchar_t *ndl)
{
    size_t nlen;
    const wchar_t *p;
    if (!ndl || !ndl[0]) return 1;
    if (!hay || !hay[0]) return 0;
    nlen = wcslen(ndl);
    for (p = hay; *p; p++) {
        if (_wcsnicmp(p, ndl, nlen) == 0) return 1;
    }
    return 0;
}

static void rev_dlg_populate(RevDlgState *st)
{
    wchar_t q[128] = L"";
    int i;
    if (!st || !st->h_list) return;
    if (st->h_filter) GetWindowTextW(st->h_filter, q, 128);
    ListView_DeleteAllItems(st->h_list);
    st->vis_cnt = 0;

    for (i = 0; i < st->count; i++) {
        if (q[0] &&
            !rev_wcsistr(st->items[i].title, q) &&
            !rev_wcsistr(st->items[i].snippet, q) &&
            !rev_wcsistr(st->items[i].filename, q)) {
            continue;
        }
        {
            LVITEMW lvi;
            wchar_t tbuf[32];
            time_t tt = (time_t)st->items[i].saved_at;
            struct tm *lt = localtime(&tt);
            const wchar_t *rlbl;
            int row = st->vis_cnt;
            st->vis_map[st->vis_cnt++] = i;

            if (st->is_ext_mode)
                rlbl = (_wcsicmp(st->items[i].reason, L"deleted") == 0) ? L"\u524A\u9664\u6E08" : L"\u901A\u5E38";
            else
                rlbl = (_wcsicmp(st->items[i].reason, L"delete") == 0) ? L"\u524A\u9664\u524D" : L"\u7DE8\u96C6\u524D";

            if (lt) _snwprintf(tbuf, 31, L"%04d-%02d-%02d %02d:%02d",
                               lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday, lt->tm_hour, lt->tm_min);
            else wcscpy(tbuf, L"-");
            tbuf[31] = L'\0';
            memset(&lvi, 0, sizeof(lvi));
            lvi.mask = LVIF_TEXT;
            lvi.iItem = row;
            lvi.pszText = tbuf;
            ListView_InsertItem(st->h_list, &lvi);
            ListView_SetItemText(st->h_list, row, 1, (LPWSTR)rlbl);
            ListView_SetItemText(st->h_list, row, 2, st->items[i].title);
            ListView_SetItemText(st->h_list, row, 3, st->items[i].snippet);
        }
    }
    if (st->vis_cnt > 0)
        ListView_SetItemState(st->h_list, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
}

static LRESULT CALLBACK rev_dlg_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RevDlgState *st = (RevDlgState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
    case WM_COMMAND:
        if (LOWORD(wParam) == 202 && HIWORD(wParam) == EN_CHANGE && st) {
            rev_dlg_populate(st);
            return 0;
        }
        if (LOWORD(wParam) == IDOK && st) {
            int sel = ListView_GetNextItem(st->h_list, -1, LVNI_SELECTED);
            if (sel >= 0 && sel < st->vis_cnt) {
                st->chosen_id = st->items[st->vis_map[sel]].id;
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
            if (sel >= 0 && sel < st->vis_cnt) {
                st->chosen_id = st->items[st->vis_map[sel]].id;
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
                            10, 40, 690, 300, hDlg, (HMENU)201, hi, NULL);
    {
        HWND hLbl = CreateWindowW(L"STATIC", L"\u691C\u7D22:", WS_CHILD | WS_VISIBLE, 12, 13, 38, 20, hDlg, NULL, hi, NULL);
        HWND hFl  = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 52, 10, 648, 24, hDlg, (HMENU)202, hi, NULL);
        SendMessageW(hLbl, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(hFl,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        st.h_filter = hFl;
    }
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    st.h_list = hList;
    st.vis_map = (int *)malloc((size_t)(st.count > 0 ? st.count : 1) * sizeof(int));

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

    (void)i;
    st.is_ext_mode = 0;
    rev_dlg_populate(&st);

    hOk     = CreateWindowW(L"BUTTON", L"\u9078\u629E\u3057\u305F\u7248\u3092\u5FA9\u5143", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 476, 350, 134, 28, hDlg, (HMENU)IDOK, hi, NULL);
    hCancel = CreateWindowW(L"BUTTON", L"\u9589\u3058\u308B", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 620, 350, 80, 28, hDlg, (HMENU)IDCANCEL, hi, NULL);
    SendMessageW(hList,   WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hOk,     WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hCancel, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);

    EnableWindow(g_app.hwnd, FALSE);
    SetFocus(st.h_filter ? st.h_filter : hList);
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
    free(st.vis_map);
    free(items);
}

static void do_db_restore_from_external_file(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"";
    DbCache ext_db;
    DbRevItem *items;
    RevDlgState st;
    HWND hDlg, hList, hOk, hCancel;
    LVCOLUMNW col;
    RECT rc;
    MSG msg;
    HINSTANCE hi = GetModuleHandleW(NULL);
    int i, wx = 120, wy = 120;

    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"HopNote SQLite DB (*.db)\0*.db\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&ofn)) return;

    if (!db_cache_open_file_ro(&ext_db, path)) {
        MessageBoxW(g_app.hwnd, L"\u6307\u5B9A\u3055\u308C\u305F DB \u30D5\u30A1\u30A4\u30EB\u3092\u958B\u3051\u307E\u305B\u3093\u3067\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        return;
    }

    items = (DbRevItem *)malloc(500 * sizeof(DbRevItem));
    if (!items) { db_cache_close(&ext_db); return; }
    memset(&st, 0, sizeof(st));
    st.items = items;
    st.count = db_cache_list_pages(&ext_db, items, 500);
    st.chosen_id = 0;

    if (st.count == 0) {
        free(items);
        db_cache_close(&ext_db);
        MessageBoxW(g_app.hwnd, L"\u3053\u306E DB \u30D5\u30A1\u30A4\u30EB\u306B\u306F\u30DA\u30FC\u30B8\u304C\u898B\u3064\u304B\u308A\u307E\u305B\u3093\u3067\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }

    {
        WNDCLASSEXW wc;
        if (!GetClassInfoExW(hi, L"HopNoteRevDlgClass", &wc)) {
            memset(&wc, 0, sizeof(wc));
            wc.cbSize = sizeof(wc);
            wc.lpfnWndProc = rev_dlg_proc;
            wc.hInstance = hi;
            wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
            wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
            wc.lpszClassName = L"HopNoteRevDlgClass";
            RegisterClassExW(&wc);
        }
    }
    if (GetWindowRect(g_app.hwnd, &rc)) { wx = rc.left + 80; wy = rc.top + 80; }

    hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"HopNoteRevDlgClass",
                           L"\u5916\u90E8 DB \u304B\u3089\u30E1\u30E2\u3092\u9078\u3093\u3067\u5FA9\u5143",
                           WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           wx, wy, 720, 420, g_app.hwnd, NULL, hi, NULL);
    if (!hDlg) { free(items); db_cache_close(&ext_db); return; }
    SetWindowLongPtrW(hDlg, GWLP_USERDATA, (LONG_PTR)&st);

    hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                            10, 40, 690, 300, hDlg, (HMENU)201, hi, NULL);
    {
        HWND hLbl = CreateWindowW(L"STATIC", L"\u691C\u7D22:", WS_CHILD | WS_VISIBLE, 12, 13, 38, 20, hDlg, NULL, hi, NULL);
        HWND hFl  = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 52, 10, 648, 24, hDlg, (HMENU)202, hi, NULL);
        SendMessageW(hLbl, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(hFl,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        st.h_filter = hFl;
    }
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    st.h_list = hList;
    st.vis_map = (int *)malloc((size_t)(st.count > 0 ? st.count : 1) * sizeof(int));

    memset(&col, 0, sizeof(col));
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.cx = 128; col.pszText = L"\u66F4\u65B0\u65E5\u6642";
    ListView_InsertColumn(hList, 0, &col);
    col.cx = 64;  col.pszText = L"\u72B6\u614B";
    ListView_InsertColumn(hList, 1, &col);
    col.cx = 180; col.pszText = L"\u30DA\u30FC\u30B8";
    ListView_InsertColumn(hList, 2, &col);
    col.cx = 290; col.pszText = L"\u5185\u5BB9\u629C\u7C8B";
    ListView_InsertColumn(hList, 3, &col);

    (void)i;
    st.is_ext_mode = 1;
    rev_dlg_populate(&st);

    hOk     = CreateWindowW(L"BUTTON", L"\u9078\u629E\u3057\u305F\u30E1\u30E2\u3092\u5FA9\u5143", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 476, 350, 134, 28, hDlg, (HMENU)IDOK, hi, NULL);
    hCancel = CreateWindowW(L"BUTTON", L"\u9589\u3058\u308B", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 620, 350, 80, 28, hDlg, (HMENU)IDCANCEL, hi, NULL);
    SendMessageW(hList,   WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hOk,     WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    SendMessageW(hCancel, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);

    EnableWindow(g_app.hwnd, FALSE);
    SetFocus(st.h_filter ? st.h_filter : hList);
    while (IsWindow(hDlg) && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            DestroyWindow(hDlg);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    EnableWindow(g_app.hwnd, TRUE);
    SetForegroundWindow(g_app.hwnd);

    if (st.chosen_id > 0) {
        wchar_t rtitle[CS_MAX_TITLE];
        wchar_t *body = db_cache_load_page_body(&ext_db, st.chosen_id, rtitle, CS_MAX_TITLE);
        if (body) {
            int idx;
            flush_current_page();
            idx = cs_store_create_or_open(&g_app.store, rtitle[0] ? rtitle : L"Restored", L"");
            if (idx >= 0) {
                wchar_t *old_b = g_app.store.pages[idx].body ? _wcsdup(g_app.store.pages[idx].body) : NULL;
                cs_store_save_page(&g_app.store, idx, body);
                if (!g_app.store.is_vault)
                    db_cache_record_save(&g_app.db, &g_app.store.pages[idx], old_b);
                free(old_b);
                refresh_query();
                refresh_tree();
                open_page_by_index(idx, 1);
            }
            free(body);
        }
    }
    free(st.vis_map);
    free(items);
    db_cache_close(&ext_db);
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

static void do_empty_trash(void)
{
    int p_pages = 0, p_revs = 0;
    int64_t before_b = 0, after_b = 0;
    int ans;

    if (g_app.store.is_vault || !g_app.db.handle) {
        MessageBoxW(g_app.hwnd, L"\u30B4\u30DF\u7BB1\u306F\u7A7A\u3067\u3059\u3002", APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }
    ans = MessageBoxW(g_app.hwnd,
                      L"\u30B4\u30DF\u7BB1\u306E\u524A\u9664\u6E08\u307F\u30E1\u30E2\u3092\u3059\u3079\u3066\u5B8C\u5168\u306B\u6D88\u53BB\u3057\u3001DB \u3092\u6700\u9069\u5316\u3057\u307E\u3059\u304B\uFF1F\n"
                      L"(\u901A\u5E38\u30DA\u30FC\u30B8\u306E\u7DE8\u96C6\u5C65\u6B74\u306F\u6B8B\u308A\u307E\u3059\u3002\u3053\u306E\u64CD\u4F5C\u306F\u53D6\u308A\u6D88\u305B\u307E\u305B\u3093)",
                      L"\u30B4\u30DF\u7BB1\u3092\u7A7A\u306B\u3059\u308B", MB_YESNO | MB_ICONWARNING);
    if (ans != IDYES) return;

    flush_current_page();
    db_cache_sync_store(&g_app.db, &g_app.store);
    db_cache_get_stats(&g_app.db, NULL, NULL, NULL, &before_b);
    if (db_cache_compact(&g_app.db, 1, 0, &p_pages, &p_revs)) {
        wchar_t done[256];
        db_cache_get_stats(&g_app.db, NULL, NULL, NULL, &after_b);
        refresh_tree();
        _snwprintf(done, 255,
                   L"\u30B4\u30DF\u7BB1\u3092\u7A7A\u306B\u3057\u307E\u3057\u305F\u3002\n"
                   L"\u30FB\u5B8C\u5168\u6D88\u53BB: \u30DA\u30FC\u30B8 %d \u4EF6 / \u524A\u9664\u5C65\u6B74 %d \u4EF6\n"
                   L"\u30FBDB \u30B5\u30A4\u30BA: %lld KB \u2192 %lld KB",
                   p_pages, p_revs,
                   (long long)((before_b + 1023) / 1024),
                   (long long)((after_b + 1023) / 1024));
        done[255] = L'\0';
        MessageBoxW(g_app.hwnd, done, APP_TITLE, MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBoxW(g_app.hwnd, L"\u30B4\u30DF\u7BB1\u306E\u6D88\u53BB\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
    }
}

static void do_db_compact(void)
{
    int act = 0, del = 0, rev = 0, p_pages = 0, p_revs = 0;
    int64_t before_b = 0, after_b = 0;
    wchar_t prompt[512];
    int ans;

    if (g_app.store.is_vault || !g_app.db.handle) {
        MessageBoxW(g_app.hwnd,
                    L"\u3053\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3067\u306F _hopnote.db \u3092\u4F7F\u7528\u3057\u3066\u3044\u307E\u305B\u3093\u3002",
                    APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }

    flush_current_page();
    db_cache_sync_store(&g_app.db, &g_app.store);
    db_cache_get_stats(&g_app.db, &act, &del, &rev, &before_b);

    _snwprintf(prompt, 511,
               L"\u73FE\u5728\u306E DB \u72B6\u614B (_hopnote.db):\n"
               L"\u30FB\u901A\u5E38\u30DA\u30FC\u30B8: %d \u4EF6 / \u524A\u9664\u6E08\u307F(\u30B4\u30DF\u7BB1): %d \u4EF6 / \u5C65\u6B74: %d \u4EF6\n"
               L"\u30FB\u30B5\u30A4\u30BA: %lld KB\n\n"
               L"\u30FB\u306F\u3044: \u30B4\u30DF\u7BB1\u3092\u5B8C\u5168\u6D88\u53BB\uFF0B\u53E4\u3044\u5C65\u6B74\u3092\u6574\u7406(\u5404\u30DA\u30FC\u30B8\u6700\u65B05\u4EF6)\u3057\u3066 VACUUM\n"
               L"\u30FB\u3044\u3044\u3048: \u30B4\u30DF\u7BB1\u30FB\u5C65\u6B74\u306F\u6B8B\u3057\u305F\u307E\u307E VACUUM (\u7A7A\u304D\u9818\u57DF\u56DE\u53CE)\u306E\u307F\n"
               L"\u30FB\u30AD\u30E3\u30F3\u30BB\u30EB: \u4E2D\u6B62",
               act, del, rev, (long long)((before_b + 1023) / 1024));
    prompt[511] = L'\0';

    ans = MessageBoxW(g_app.hwnd, prompt, L"DB \u6574\u7406\u30FB\u30B3\u30F3\u30D1\u30AF\u30C8\u5316",
                      MB_YESNOCANCEL | MB_ICONQUESTION);
    if (ans == IDCANCEL) return;

    if (db_cache_compact(&g_app.db, (ans == IDYES) ? 1 : 0, (ans == IDYES) ? 5 : 0, &p_pages, &p_revs)) {
        wchar_t done[256];
        db_cache_get_stats(&g_app.db, NULL, NULL, NULL, &after_b);
        _snwprintf(done, 255,
                   L"DB \u306E\u30B3\u30F3\u30D1\u30AF\u30C8\u5316\u304C\u5B8C\u4E86\u3057\u307E\u3057\u305F\u3002\n"
                   L"\u30FB\u5B8C\u5168\u524A\u9664: \u30DA\u30FC\u30B8 %d \u4EF6 / \u5C65\u6B74 %d \u4EF6\n"
                   L"\u30FB\u30B5\u30A4\u30BA: %lld KB \u2192 %lld KB",
                   p_pages, p_revs,
                   (long long)((before_b + 1023) / 1024),
                   (long long)((after_b + 1023) / 1024));
        done[255] = L'\0';
        refresh_tree();
        MessageBoxW(g_app.hwnd, done, APP_TITLE, MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBoxW(g_app.hwnd, L"DB \u306E\u30B3\u30F3\u30D1\u30AF\u30C8\u5316\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002",
                    APP_TITLE, MB_OK | MB_ICONWARNING);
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
    MoveWindow(g_app.h_howm_btn_ref,  266, 7, 56, 24, TRUE);
    if (g_app.h_howm_chk_top)
        MoveWindow(g_app.h_howm_chk_top, 328, 10, 74, 20, TRUE);
    MoveWindow(g_app.h_howm_stat,     cw - 200 > 406 ? cw - 200 : 406, 11, 192, 18, TRUE);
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
    case WM_EXITSIZEMOVE: {
        RECT wr;
        if (GetWindowRect(hwnd, &wr)) {
            g_app.howm_x = wr.left;
            g_app.howm_y = wr.top;
            g_app.howm_w = wr.right - wr.left;
            g_app.howm_h = wr.bottom - wr.top;
            save_ini();
        }
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_HOWM_DONE_CHK || LOWORD(wParam) == IDC_HOWM_REFRESH) {
            flush_current_page();
            howm_refresh();
            return 0;
        }
        if (LOWORD(wParam) == IDC_HOWM_TOPMOST) {
            g_app.howm_topmost = (SendMessageW(g_app.h_howm_chk_top, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
            SetWindowPos(hwnd, g_app.howm_topmost ? HWND_TOPMOST : HWND_NOTOPMOST,
                         0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            save_ini();
            return 0;
        }
        if (LOWORD(wParam) == IDC_HOWM_MARK_DONE) {
            howm_mark_selected_done();
            refresh_home_howm();
            if (g_app.on_home) { layout_controls(); InvalidateRect(g_app.hwnd, NULL, FALSE); }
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
                    g_app.howm_open = 0;
                    save_ini();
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
                    refresh_home_howm();
                    if (g_app.on_home) { layout_controls(); InvalidateRect(g_app.hwnd, NULL, FALSE); }
                    return 0;
                }
            }
        }
        break;
    }
    case WM_CLOSE:
        g_app.howm_open = 0;
        save_ini();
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
        int ww = g_app.howm_w >= 360 ? g_app.howm_w : 780;
        int wh = g_app.howm_h >= 220 ? g_app.howm_h : 480;
        if (g_app.howm_x > -90000 && g_app.howm_y > -90000) {
            wx = g_app.howm_x;
            wy = g_app.howm_y;
        } else if (GetWindowRect(g_app.hwnd, &rc)) {
            wx = rc.left + 90;
            wy = rc.top + 80;
        }
        g_app.h_howm_wnd = CreateWindowExW(
            WS_EX_TOOLWINDOW | (g_app.howm_topmost ? WS_EX_TOPMOST : 0), L"HopNoteHowmClass",
            L"HopNote \u4E88\u5B9A\u30FBTODO (howm \u30EA\u30DE\u30A4\u30F3\u30C0) [Ctrl+Shift+T]",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            wx, wy, ww, wh, NULL, NULL, hi, NULL);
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
        g_app.h_howm_chk_top = CreateWindowW(L"BUTTON", TR(L"\u6700\u524D\u9762", L"Pin Top"),
                                             WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                             0, 0, 0, 0, g_app.h_howm_wnd, (HMENU)IDC_HOWM_TOPMOST, hi, NULL);
        SendMessageW(g_app.h_howm_chk_top, BM_SETCHECK, g_app.howm_topmost ? BST_CHECKED : BST_UNCHECKED, 0);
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
        SendMessageW(g_app.h_howm_chk_top,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_howm_stat,     WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_howm_list,     WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        howm_layout(g_app.h_howm_wnd);
    }

    if (!g_app.howm_open) {
        g_app.howm_open = 1;
        save_ini();
    }
    howm_refresh();
    ShowWindow(g_app.h_howm_wnd, SW_SHOW);
    SetForegroundWindow(g_app.h_howm_wnd);
    SetFocus(g_app.h_howm_list);
}

static void do_insert_howm_kind(wchar_t kind)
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
    _snwprintf(buf, 31, L"[%04d-%02d-%02d]%lc ", st.wYear, st.wMonth, st.wDay, kind);
    buf[31] = L'\0';
    SetFocus(g_app.h_editor);
    SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)buf);
}

static void do_insert_howm_reminder(void)
{
    do_insert_howm_kind(L'+');
}

static void show_fmt_howm_menu(void)
{
    HMENU hm = CreatePopupMenu();
    RECT rc;
    int cmd;
    AppendMenuW(hm, MF_STRING, 1, L"[+ TODO]  \u6642\u9593\u3067\u3058\u308F\u3058\u308F\u6D6E\u4E0A");
    AppendMenuW(hm, MF_STRING, 2, L"[! \u7DE0\u5207]  \u671F\u65E5\u304C\u8FD1\u3065\u304F\u3068\u6025\u6D6E\u4E0A");
    AppendMenuW(hm, MF_STRING, 3, L"[@ \u4E88\u5B9A]  \u5F53\u65E5\u306B\u5411\u3051\u3066\u6D6E\u4E0A");
    AppendMenuW(hm, MF_STRING, 4, L"[- \u899A\u66F8]  \u6642\u9593\u3067\u81EA\u7136\u306B\u6C88\u3080");
    AppendMenuW(hm, MF_STRING, 5, L"[~ \u4FDD\u7559]  \u305F\u307E\u306B\u6D6E\u304D\u6C88\u307F");
    AppendMenuW(hm, MF_STRING, 6, L"[. \u5B8C\u4E86]  \u5B8C\u4E86\u6E08\u307F\u306B\u3059\u308B");
    AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hm, MF_STRING, 7, L"\u4E88\u5B9A\u30FBTODO \u4E00\u89A7\u3092\u958B\u304F (Ctrl+Shift+T)");

    GetWindowRect(g_app.h_fmt[15], &rc);
    cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                              rc.left, rc.bottom, 0, g_app.hwnd, NULL);
    DestroyMenu(hm);
    switch (cmd) {
    case 1: do_insert_howm_kind(L'+'); break;
    case 2: do_insert_howm_kind(L'!'); break;
    case 3: do_insert_howm_kind(L'@'); break;
    case 4: do_insert_howm_kind(L'-'); break;
    case 5: do_insert_howm_kind(L'~'); break;
    case 6: do_insert_howm_kind(L'.'); break;
    case 7: show_howm_window(); break;
    }
}

static void ensure_snippets_dir(wchar_t *out_dir, size_t cap)
{
    wchar_t exe_dir[MAX_PATH * 2], pat[MAX_PATH * 2];
    WIN32_FIND_DATAW fd;
    HANDLE hf;
    int has_any = 0;

    get_exe_dir(exe_dir, MAX_PATH * 2);
    _snwprintf(out_dir, cap - 1, L"%ls\\snippets", exe_dir);
    out_dir[cap - 1] = L'\0';
    CreateDirectoryW(out_dir, NULL);

    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*.*", out_dir);
    pat[MAX_PATH * 2 - 1] = L'\0';
    hf = FindFirstFileW(pat, &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                has_any = 1;
                break;
            }
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }

    if (!has_any) {
        static const struct { const wchar_t *name; const char *utf8; } seeds[7] = {
            { L"\u65E5\u5831.md",
              "## {{date}} \xE6\x97\xA5\xE5\xA0\xB1\r\n"
              "- \xE4\xBB\x8A\xE6\x97\xA5\xE3\x82\x84\xE3\x81\xA3\xE3\x81\x9F\xE3\x81\x93\xE3\x81\xA8:\r\n  - \r\n"
              "- \xE6\x98\x8E\xE6\x97\xA5\xE3\x82\x84\xE3\x82\x8B\xE3\x81\x93\xE3\x81\xA8:\r\n  - [{{date}}]+ \r\n"
              "- \xE3\x83\xA1\xE3\x83\xA2:\r\n  - \r\n"
              "#\xE6\x97\xA5\xE5\xA0\xB1\r\n" },
            { L"\u8B70\u4E8B\u9332.md",
              "## \xE8\xAD\xB0\xE4\xBA\x8B\xE9\x8C\xB2 ({{datetime}})\r\n"
              "- \xE5\x8F\x82\xE5\x8A\xA0\xE8\x80\x85: \r\n"
              "- \xE8\xAD\xB0\xE9\xA1\x8C: \r\n"
              "- \xE6\xB1\xBA\xE5\xAE\x9A\xE4\xBA\x8B\xE9\xA0\x85:\r\n  - \r\n"
              "- \xE3\x82\xA2\xE3\x82\xAF\xE3\x82\xB7\xE3\x83\xA7\xE3\x83\xB3:\r\n  - [{{date}}]! \r\n"
              "#\xE8\xAD\xB0\xE4\xBA\x8B\xE9\x8C\xB2\r\n" },
            { L"\u30C1\u30A7\u30C3\u30AF\u30EA\u30B9\u30C8.md",
              "- [ ] \r\n- [ ] \r\n- [ ] \r\n" },
            { L"\u30B3\u30FC\u30C9\u30D6\u30ED\u30C3\u30AF.md",
              "```\r\n\r\n```\r\n" },
            { L"Markdown\u8868.md",
              "| \xE9\xA0\x85\xE7\x9B\xAE | \xE5\x86\x85\xE5\xAE\xB9 | \xE5\x82\x99\xE8\x80\x83 |\r\n"
              "| --- | --- | --- |\r\n"
              "|  |  |  |\r\n" },
            { L"\u6298\u308A\u305F\u305F\u307F.md",
              "<details>\r\n<summary>\xE3\x82\xBF\xE3\x82\xA4\xE3\x83\x88\xE3\x83\xAB</summary>\r\n\r\n\xE6\x9C\xAC\xE6\x96\x87\r\n\r\n</details>\r\n" },
            { L"Cosense\u88C5\u98FE\u30BB\u30C3\u30C8.md",
              "[*** \xE5\xA4\xA7\xE8\xA6\x8B\xE5\x87\xBA\xE3\x81\x97]\r\n[** \xE4\xB8\xAD\xE8\xA6\x8B\xE5\x87\xBA\xE3\x81\x97]\r\n[* \xE5\xA4\xAA\xE5\xAD\x97] [/ \xE6\x96\x9C\xE4\xBD\x93] [- \xE6\x89\x93\xE6\xB6\x88] [_ \xE4\xB8\x8B\xE7\xB7\x9A]\r\n" }
        };
        int i;
        for (i = 0; i < 7; i++) {
            wchar_t fp[MAX_PATH * 2];
            FILE *f;
            _snwprintf(fp, MAX_PATH * 2 - 1, L"%ls\\%ls", out_dir, seeds[i].name);
            fp[MAX_PATH * 2 - 1] = L'\0';
            f = _wfopen(fp, L"wb");
            if (f) {
                fwrite(seeds[i].utf8, 1, strlen(seeds[i].utf8), f);
                fclose(f);
            }
        }
    }
}

static wchar_t *expand_snippet_vars(const wchar_t *src, const wchar_t *page_title)
{
    SYSTEMTIME st;
    wchar_t d_str[16], t_str[16], dt_str[32];
    const wchar_t *ttl = (page_title && page_title[0]) ? page_title : L"";
    size_t cap = wcslen(src) + 256, len = 0;
    wchar_t *out = (wchar_t *)malloc(cap * sizeof(wchar_t));
    const wchar_t *p = src;
    if (!out) return NULL;

    GetLocalTime(&st);
    _snwprintf(d_str,  15, L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay); d_str[15] = L'\0';
    _snwprintf(t_str,  15, L"%02d:%02d", st.wHour, st.wMinute); t_str[15] = L'\0';
    _snwprintf(dt_str, 31, L"%04d-%02d-%02d %02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute); dt_str[31] = L'\0';

    while (*p) {
        const wchar_t *rep = NULL;
        size_t skip = 0;
        if (wcsncmp(p, L"{{date}}", 8) == 0)         { rep = d_str;  skip = 8;  }
        else if (wcsncmp(p, L"{{time}}", 8) == 0)    { rep = t_str;  skip = 8;  }
        else if (wcsncmp(p, L"{{datetime}}", 12) == 0) { rep = dt_str; skip = 12; }
        else if (wcsncmp(p, L"{{title}}", 9) == 0)   { rep = ttl;    skip = 9;  }

        if (rep) {
            size_t rl = wcslen(rep);
            if (len + rl + 2 >= cap) {
                cap = (len + rl + 256) * 2;
                out = (wchar_t *)realloc(out, cap * sizeof(wchar_t));
                if (!out) return NULL;
            }
            memcpy(out + len, rep, rl * sizeof(wchar_t));
            len += rl;
            p += skip;
        } else {
            if (len + 2 >= cap) {
                cap = (len + 256) * 2;
                out = (wchar_t *)realloc(out, cap * sizeof(wchar_t));
                if (!out) return NULL;
            }
            out[len++] = *p++;
        }
    }
    out[len] = L'\0';
    return out;
}

static void paste_text_to_external_window(HWND hTarget, const wchar_t *text)
{
    size_t len;
    HGLOBAL hg;
    wchar_t *dst;
    if (!text || !text[0]) return;
    len = wcslen(text);
    hg = GlobalAlloc(GMEM_MOVEABLE, (len + 1) * sizeof(wchar_t));
    if (!hg) return;
    dst = (wchar_t *)GlobalLock(hg);
    if (!dst) { GlobalFree(hg); return; }
    memcpy(dst, text, (len + 1) * sizeof(wchar_t));
    GlobalUnlock(hg);

    if (OpenClipboard(g_app.hwnd)) {
        EmptyClipboard();
        SetClipboardData(CF_UNICODETEXT, hg);
        CloseClipboard();
        g_app.last_clip_seq = GetClipboardSequenceNumber();
    } else {
        GlobalFree(hg);
        return;
    }

    if (hTarget && IsWindow(hTarget) && hTarget != g_app.hwnd) {
        INPUT inp[4];
        SetForegroundWindow(hTarget);
        Sleep(60);
        memset(inp, 0, sizeof(inp));
        inp[0].type = INPUT_KEYBOARD; inp[0].ki.wVk = VK_CONTROL;
        inp[1].type = INPUT_KEYBOARD; inp[1].ki.wVk = 'V';
        inp[2].type = INPUT_KEYBOARD; inp[2].ki.wVk = 'V';        inp[2].ki.dwFlags = KEYEVENTF_KEYUP;
        inp[3].type = INPUT_KEYBOARD; inp[3].ki.wVk = VK_CONTROL; inp[3].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(4, inp, sizeof(INPUT));
    }
}

static void show_snippets_popup(int for_external)
{
    wchar_t sdir[MAX_PATH * 2], pat[MAX_PATH * 2];
    wchar_t files[48][MAX_PATH];
    wchar_t labels[48][MAX_PATH];
    int cnt = 0, i, cmd;
    WIN32_FIND_DATAW fd;
    HANDLE hf;
    HMENU hm;
    HWND hPrev = for_external ? GetForegroundWindow() : NULL;
    POINT pt;

    ensure_snippets_dir(sdir, MAX_PATH * 2);
    _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*.*", sdir);
    pat[MAX_PATH * 2 - 1] = L'\0';
    hf = FindFirstFileW(pat, &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            const wchar_t *ext;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            ext = wcsrchr(fd.cFileName, L'.');
            if (!ext || (_wcsicmp(ext, L".md") != 0 && _wcsicmp(ext, L".txt") != 0 && _wcsicmp(ext, L".sb") != 0))
                continue;
            if (cnt >= 48) break;
            wcsncpy(files[cnt], fd.cFileName, MAX_PATH - 1);
            files[cnt][MAX_PATH - 1] = L'\0';
            {
                size_t sl = (size_t)(ext - fd.cFileName);
                if (sl >= MAX_PATH) sl = MAX_PATH - 1;
                memcpy(labels[cnt], fd.cFileName, sl * sizeof(wchar_t));
                labels[cnt][sl] = L'\0';
            }
            cnt++;
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }

    hm = CreatePopupMenu();
    for (i = 0; i < cnt; i++) {
        AppendMenuW(hm, MF_STRING, (UINT_PTR)(100 + i), labels[i]);
    }
    if (cnt > 0) AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hm, MF_STRING, 1, L"\u30B9\u30CB\u30DA\u30C3\u30C8\u30D5\u30A9\u30EB\u30C0\u3092\u958B\u304F (snippets/)");

    if (!for_external && g_app.h_fmt[19] && IsWindowVisible(g_app.h_fmt[19])) {
        RECT rc;
        GetWindowRect(g_app.h_fmt[19], &rc);
        pt.x = rc.left;
        pt.y = rc.bottom;
    } else {
        GetCursorPos(&pt);
        SetForegroundWindow(g_app.hwnd);
    }

    cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                              pt.x, pt.y, 0, g_app.hwnd, NULL);
    PostMessageW(g_app.hwnd, WM_NULL, 0, 0);
    DestroyMenu(hm);

    if (cmd == 1) {
        ShellExecuteW(g_app.hwnd, L"open", sdir, NULL, NULL, SW_SHOWNORMAL);
        return;
    }
    if (cmd >= 100 && cmd < 100 + cnt) {
        wchar_t full[MAX_PATH * 2];
        HANDLE h;
        LARGE_INTEGER fsz;
        _snwprintf(full, MAX_PATH * 2 - 1, L"%ls\\%ls", sdir, files[cmd - 100]);
        full[MAX_PATH * 2 - 1] = L'\0';
        h = CreateFileW(full, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            if (GetFileSizeEx(h, &fsz) && fsz.QuadPart > 0 && fsz.QuadPart < (1LL << 20)) {
                char *raw = (char *)malloc((size_t)fsz.QuadPart);
                DWORD rd = 0;
                if (raw && ReadFile(h, raw, (DWORD)fsz.QuadPart, &rd, NULL)) {
                    wchar_t *wraw = cs_decode_text_auto(raw, rd);
                    if (wraw) {
                        const wchar_t *pttl = (!for_external && !g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count)
                                            ? g_app.store.pages[g_app.cur_page].title : L"";
                        wchar_t *exp = expand_snippet_vars(wraw, pttl);
                        if (exp) {
                            if (for_external) {
                                paste_text_to_external_window(hPrev, exp);
                            } else if (!g_app.on_home && g_app.h_editor) {
                                if (g_app.view_mode == VIEW_READ) {
                                    g_app.view_mode = VIEW_EDIT;
                                    layout_controls();
                                    update_toolbar_labels();
                                }
                                SetFocus(g_app.h_editor);
                                SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)exp);
                            }
                            free(exp);
                        }
                        free(wraw);
                    }
                }
                free(raw);
            }
            CloseHandle(h);
        }
    }
}

typedef struct TagCount {
    wchar_t name[96];
    int     cnt;
} TagCount;

static int cmp_tag_count_desc(const void *a, const void *b)
{
    const TagCount *ta = (const TagCount *)a;
    const TagCount *tb = (const TagCount *)b;
    if (ta->cnt != tb->cnt) return tb->cnt - ta->cnt;
    return _wcsicmp(ta->name, tb->name);
}

static void show_fmt_tag_menu(void)
{
    TagCount tags[64];
    int tcnt = 0, i, j, k, cmd;
    HMENU hm;
    RECT rc;

    for (i = 0; i < g_app.store.count; i++) {
        const CsPage *p = &g_app.store.pages[i];
        for (j = 0; j < p->link_cnt; j++) {
            const wchar_t *lk = p->links[j];
            if (!lk || !lk[0] || wcslen(lk) >= 90) continue;
            for (k = 0; k < tcnt; k++) {
                if (_wcsicmp(tags[k].name, lk) == 0) { tags[k].cnt++; break; }
            }
            if (k == tcnt && tcnt < 64) {
                wcsncpy(tags[tcnt].name, lk, 95);
                tags[tcnt].name[95] = L'\0';
                tags[tcnt].cnt = 1;
                tcnt++;
            }
        }
    }
    if (tcnt > 1) qsort(tags, (size_t)tcnt, sizeof(TagCount), cmp_tag_count_desc);
    if (tcnt > 36) tcnt = 36;

    hm = CreatePopupMenu();
    AppendMenuW(hm, MF_STRING, 1, L"\u65B0\u3057\u3044 #\u30BF\u30B0 \u3092\u5165\u529B");
    if (tcnt > 0) AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    for (i = 0; i < tcnt; i++) {
        wchar_t lbl[120];
        _snwprintf(lbl, 119, L"#%ls (%d)", tags[i].name, tags[i].cnt);
        lbl[119] = L'\0';
        AppendMenuW(hm, MF_STRING, (UINT_PTR)(100 + i), lbl);
    }

    GetWindowRect(g_app.h_fmt[12], &rc);
    cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                              rc.left, rc.bottom, 0, g_app.hwnd, NULL);
    DestroyMenu(hm);

    if (cmd == 1) {
        editor_wrap_selection(L"#", L" ", L"\u30BF\u30B0");
    } else if (cmd >= 100 && cmd < 100 + tcnt) {
        wchar_t ins[120];
        _snwprintf(ins, 119, L"#%ls ", tags[cmd - 100].name);
        ins[119] = L'\0';
        SetFocus(g_app.h_editor);
        SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)ins);
    }
}

static int parse_hotkey_spec(const wchar_t *spec, UINT *out_mod, UINT *out_vk)
{
    wchar_t buf[64], *p, *tok;
    UINT mod = 0, vk = 0;
    if (!spec || !spec[0]) return 0;
    if (_wcsicmp(spec, L"NONE") == 0 || _wcsicmp(spec, L"OFF") == 0) return 0;
    wcsncpy(buf, spec, 63);
    buf[63] = L'\0';
    p = buf;
    while (*p) {
        while (*p == L' ' || *p == L'+') p++;
        if (!*p) break;
        tok = p;
        while (*p && *p != L'+') p++;
        if (*p) *p++ = L'\0';
        {
            size_t l = wcslen(tok);
            while (l > 0 && tok[l - 1] == L' ') tok[--l] = L'\0';
        }
        if (_wcsicmp(tok, L"Ctrl") == 0 || _wcsicmp(tok, L"Control") == 0) mod |= MOD_CONTROL;
        else if (_wcsicmp(tok, L"Alt") == 0) mod |= MOD_ALT;
        else if (_wcsicmp(tok, L"Shift") == 0) mod |= MOD_SHIFT;
        else if (_wcsicmp(tok, L"Win") == 0) mod |= MOD_WIN;
        else if (tok[0] && !tok[1] && ((tok[0] >= L'A' && tok[0] <= L'Z') || (tok[0] >= L'a' && tok[0] <= L'z') || (tok[0] >= L'0' && tok[0] <= L'9'))) {
            vk = (UINT)towupper(tok[0]);
        } else if ((tok[0] == L'F' || tok[0] == L'f') && tok[1] >= L'1' && tok[1] <= L'9') {
            int fn = _wtoi(tok + 1);
            if (fn >= 1 && fn <= 12) vk = (UINT)(VK_F1 + fn - 1);
        } else if (_wcsicmp(tok, L"Space") == 0) vk = VK_SPACE;
        else if (_wcsicmp(tok, L"Insert") == 0 || _wcsicmp(tok, L"Ins") == 0) vk = VK_INSERT;
    }
    if (vk == 0 || mod == 0) return 0;
    *out_mod = mod;
    *out_vk = vk;
    return 1;
}

static void unregister_all_hotkeys(HWND hwnd)
{
    UnregisterHotKey(hwnd, HOTKEY_SCRAP);
    UnregisterHotKey(hwnd, HOTKEY_PAD);
    UnregisterHotKey(hwnd, HOTKEY_HELP);
    UnregisterHotKey(hwnd, HOTKEY_SNIPPET);
}

static void register_all_hotkeys(HWND hwnd)
{
    UINT mod, vk;
    unregister_all_hotkeys(hwnd);
    if (parse_hotkey_spec(g_app.hk_scrap, &mod, &vk)) RegisterHotKey(hwnd, HOTKEY_SCRAP, mod, vk);
    if (parse_hotkey_spec(g_app.hk_pad,   &mod, &vk)) RegisterHotKey(hwnd, HOTKEY_PAD,   mod, vk);
    if (parse_hotkey_spec(g_app.hk_help,  &mod, &vk)) RegisterHotKey(hwnd, HOTKEY_HELP,  mod, vk);
    if (parse_hotkey_spec(g_app.hk_snip,  &mod, &vk)) RegisterHotKey(hwnd, HOTKEY_SNIPPET, mod, vk);
}

static void do_edit_hotkey(int which)
{
    wchar_t *dst = (which == 0) ? g_app.hk_scrap
                 : (which == 1) ? g_app.hk_pad
                 : (which == 2) ? g_app.hk_help
                                : g_app.hk_snip;
    const wchar_t *name = (which == 0) ? L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u5373\u30B9\u30AF\u30E9\u30C3\u30D7"
                        : (which == 1) ? L"\u7D19\u675F\u4ED8\u7B8B"
                        : (which == 2) ? L"\u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8"
                                       : L"\u5B9A\u578B\u6587\u30B9\u30CB\u30DA\u30C3\u30C8\u767A\u884C";
    wchar_t buf[32], lbl[160];
    wcsncpy(buf, dst, 31); buf[31] = L'\0';
    _snwprintf(lbl, 159, L"%ls (\u4F8B: Ctrl+Alt+I / Ctrl+Shift+F12 / NONE \u3067\u7121\u52B9):", name);
    lbl[159] = L'\0';
    if (prompt_text_dialog_ex(g_app.hwnd, L"\u30B0\u30ED\u30FC\u30D0\u30EB\u30DB\u30C3\u30C8\u30AD\u30FC\u8A2D\u5B9A", lbl, buf, 32, 0, 1)) {
        UINT m = 0, v = 0;
        if (_wcsicmp(buf, L"NONE") == 0 || _wcsicmp(buf, L"OFF") == 0 || parse_hotkey_spec(buf, &m, &v)) {
            wcsncpy(dst, buf, 31);
            dst[31] = L'\0';
            register_all_hotkeys(g_app.hwnd);
            save_ini();
        } else {
            MessageBoxW(g_app.hwnd,
                        L"\u66F8\u5F0F\u304C\u89E3\u91C8\u3067\u304D\u307E\u305B\u3093\u3067\u3057\u305F\u3002\n\u4F8B: Ctrl+Alt+I / Ctrl+Shift+F12 / Win+Alt+S / NONE",
                        APP_TITLE, MB_OK | MB_ICONWARNING);
        }
    }
}

static LRESULT CALLBACK help_edit_sub_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_KEYDOWN && (wParam == VK_ESCAPE || wParam == VK_F1)) {
        if (g_app.help_standalone) PostQuitMessage(0);
        else ShowWindow(g_app.h_help_wnd, SW_HIDE);
        return 0;
    }
    return CallWindowProcW(g_app.orig_help_edit_proc, hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK help_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SIZE:
        if (g_app.h_help_edit) {
            RECT rc;
            GetClientRect(hwnd, &rc);
            MoveWindow(g_app.h_help_edit, 0, 0, rc.right - rc.left, rc.bottom - rc.top, TRUE);
        }
        return 0;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
        if ((HWND)lParam == g_app.h_help_edit) {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, g_app.rctx.th.text);
            SetBkColor(hdc, g_app.rctx.th.card_bg);
            return (LRESULT)g_app.hbr_edit_bg;
        }
        break;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE || wParam == VK_F1) {
            if (g_app.help_standalone) PostQuitMessage(0);
            else ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        break;
    case WM_CLOSE:
        if (g_app.help_standalone) {
            DestroyWindow(hwnd);
            PostQuitMessage(0);
        } else {
            ShowWindow(hwnd, SW_HIDE);
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void show_cheatsheet_window(void)
{
    static int cls_reg = 0;
    HINSTANCE hi = GetModuleHandleW(NULL);
    static const wchar_t *k_text =
        L"HopNote " HN_W(HOPNOTE_VERSION) L"  \u8A18\u6CD5\u30FB\u64CD\u4F5C\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8  (Esc \u3067\u9589\u3058\u308B)\r\n"
        L"====================================================\r\n"
        L"\r\n"
        L"\u25A0 \u30EA\u30F3\u30AF & 2\u30DB\u30C3\u30D7\u30EA\u30F3\u30AF (Cosense / Markdown \u4E21\u5BFE\u5FDC)\r\n"
        L"  [\u30DA\u30FC\u30B8\u540D]  /  [[\u30DA\u30FC\u30B8\u540D]]  /  [[\u30DA\u30FC\u30B8\u540D|\u8868\u793A\u540D]]\r\n"
        L"  #\u30BF\u30B0  /  [\u8868\u793A\u540D](https://...)\r\n"
        L"  \u203B [ \u307E\u305F\u306F [[ \u5165\u529B\u3067\u65E2\u5B58\u30DA\u30FC\u30B8\u88DC\u5B8C / Ctrl+\u30AF\u30EA\u30C3\u30AF \u3084 F3 \u3067\u79FB\u52D5\r\n"
        L"\r\n"
        L"\u25A0 \u898B\u51FA\u3057\u30FB\u88C5\u98FE\r\n"
        L"  Markdown : # \u5927  /  ## \u4E2D  /  ### \u5C0F\r\n"
        L"             **\u592A\u5B57**  /  *\u659C\u4F53*  /  ~~\u6253\u6D88~~  /  `\u30B3\u30FC\u30C9`\r\n"
        L"  Cosense  : [*** \u5927]  /  [** \u4E2D]  /  [* \u592A\u5B57]\r\n"
        L"             [/ \u659C\u4F53]  /  [- \u6253\u6D88]  /  [_ \u4E0B\u7DDA]\r\n"
        L"\r\n"
        L"\u25A0 \u7B87\u6761\u66F8\u304D\u30FB\u5F15\u7528\u30FB\u30B3\u30FC\u30C9\u30FB\u753B\u50CF\r\n"
        L"  - \u7B87\u6761\u66F8\u304D / - [ ] \u30C1\u30A7\u30C3\u30AF / \u884C\u982D\u30B9\u30DA\u30FC\u30B9 (Tab / Shift+Tab)\r\n"
        L"  > \u5F15\u7528   /   ``` \u30B3\u30FC\u30C9\u30D6\u30ED\u30C3\u30AF   /   code:\u30D5\u30A1\u30A4\u30EB\u540D\r\n"
        L"  \u753B\u50CF: Ctrl+V \u307E\u305F\u306F D&D \u3067 image/<\u30C9\u30AD\u30E5\u30E1\u30F3\u30C8\u540D>/ \u3078\u81EA\u52D5\u4FDD\u5B58\uFF06\u8868\u793A\r\n"
        L"\r\n"
        L"\u25A0 \u4E88\u5B9A\u30FBTODO (howm \u6D6E\u304D\u6C88\u307F\u30EA\u30DE\u30A4\u30F3\u30C0)\r\n"
        L"  [2026-12-29]! \u7DE0\u5207   (\u671F\u65E5\u304C\u8FD1\u3065\u304F\u3068\u6025\u6D6E\u4E0A)\r\n"
        L"  [2026-12-29]@ \u4E88\u5B9A   (\u5F53\u65E5\u306B\u5411\u3051\u3066\u6D6E\u4E0A)\r\n"
        L"  [2026-12-29]+ TODO   (\u6642\u9593\u3067\u3058\u308F\u3058\u308F\u6D6E\u4E0A)\r\n"
        L"  [2026-12-29]- \u899A\u66F8   /  ~ \u4FDD\u7559  /  . \u5B8C\u4E86\r\n"
        L"  >>> \u30AD\u30FC\u30EF\u30FC\u30C9  (Ctrl+\u30AF\u30EA\u30C3\u30AF / F3 \u3067\u5168\u6587 Grep)\r\n"
        L"  \u203B \u66F8\u5F0F\u30D0\u30FC\u306E\u300C\u4E88\u5B9A\u25BE\u300D\u30DC\u30BF\u30F3\u304B\u3089\u30EF\u30F3\u30AF\u30EA\u30C3\u30AF\u633F\u5165\u3067\u304D\u307E\u3059\r\n"
        L"\r\n"
        L"\u25A0 \u30A2\u30A6\u30C8\u30E9\u30A4\u30F3\u7DE8\u96C6\u306E\u30B3\u30C4\r\n"
        L"  \u30FB\u30BF\u30A4\u30C8\u30EB\u3092 / \u533A\u5207\u308A (\u4F8B: \u4F01\u753B/\u7B2C1\u7AE0/\u5C0E\u5165) \u306B\u3059\u308B\u3068\u5DE6\u30C4\u30EA\u30FC\u304C\u81EA\u52D5\u968E\u5C64\u5316\r\n"
        L"  \u30FB\u5DE6\u30C4\u30EA\u30FC\u4E0A\u3067 \u2191/\u2193 \u30AD\u30FC\u3060\u3051\u3067\u9805\u76EE\u3092\u30D1\u30E9\u30D1\u30E9\u5207\u66FF\r\n"
        L"  \u30FB\u30A8\u30C7\u30A3\u30BF\u5185: Tab / Shift+Tab \u3067\u6BB5\u4E0B\u3052\u30FB\u6BB5\u4E0A\u3052\r\n"
        L"  \u30FB\u884C\u306E\u4E0A\u4E0B\u79FB\u52D5: Alt+\u2191 / Alt+\u2193 \u307E\u305F\u306F\u66F8\u5F0F\u30D0\u30FC\u306E \u2191 / \u2193 \u30DC\u30BF\u30F3 (\u8907\u6570\u884C\u9078\u629E\u5BFE\u5FDC)\r\n"
        L"\r\n"
        L"\u25A0 \u4E3B\u306A\u30B7\u30E7\u30FC\u30C8\u30AB\u30C3\u30C8\r\n"
        L"  Ctrl+N         : \u65B0\u898F\u30DA\u30FC\u30B8 (Ctrl+Shift+N / Shift++ \u3067\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u76F4\u8D77\u52D5)\r\n"
        L"  Ctrl+K / /     : \u691C\u7D22\u6B04\u3078\u30D5\u30A9\u30FC\u30AB\u30B9\r\n"
        L"  Ctrl+Shift+F   : \u5168\u6587 Grep \u691C\u7D22\r\n"
        L"  Ctrl+Shift+T   : \u4E88\u5B9A\u30FBTODO \u4E00\u89A7 (Space \u3067\u5B8C\u4E86)\r\n"
        L"  Ctrl+Shift+D   : [\u4ECA\u65E5]+ \u3092\u633F\u5165\r\n"
        L"  Ctrl+Shift+L   : \u5DE6\u30C4\u30EA\u30FC\u30DA\u30A4\u30F3\u5207\u66FF\r\n"
        L"  Ctrl+Shift+P   : \u7D19\u675F\u4ED8\u7B8B (Ctrl+Alt+S \u3067\u4ED6\u30A2\u30D7\u30EA\u304B\u3089\u547C\u51FA)\r\n"
        L"  Ctrl+Alt+V     : \u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u5373\u30B9\u30AF\u30E9\u30C3\u30D7\r\n"
        L"  Ctrl+Alt+I     : \u5B9A\u578B\u6587\u30B9\u30CB\u30DA\u30C3\u30C8\u3092\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3078\u8CBC\u4ED8 (snippets/)\r\n"
        L"  Ctrl+Alt+H     : \u3069\u306E\u30A8\u30C7\u30A3\u30BF\u304B\u3089\u3067\u3082\u3053\u306E\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8\u3092\u547C\u51FA\r\n"
        L"  Ctrl+E         : \u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F (\u30AB\u30FC\u30C9/Shift+\u30AF\u30EA\u30C3\u30AF\u5BFE\u5FDC)\r\n"
        L"  Alt+\u2190 / \u2192     : \u95B2\u89A7\u5C65\u6B74\u306E\u623B\u308B\u30FB\u9032\u3080\r\n"
        L"  Ctrl+\u2191 / \u2193    : \u4E00\u89A7\u9806\u3067\u524D\u30FB\u6B21\u306E\u30DA\u30FC\u30B8\u3078\u79FB\u52D5 (Ctrl+PgUp/PgDn \u3082\u53EF)\r\n"
        L"  Esc / F5 / F1  : \u30DB\u30FC\u30E0\u3078\u623B\u308B / \u518D\u8AAD\u8FBC / \u3053\u306E\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8 (Ctrl+/)\r\n"
        L"\r\n"
        L"\u25A0 \u30B3\u30DE\u30F3\u30C9\u30E9\u30A4\u30F3 (CLI)\r\n"
        L"  hopnote.exe --new-ext [\u30BF\u30A4\u30C8\u30EB]  : \u65B0\u898F\u4F5C\u6210\u3057\u3066\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u5373\u958B\u304F\r\n"
        L"  hopnote.exe --help               : \u3053\u306E\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8\u3092\u8868\u793A\r\n"
        L"  hopnote.exe -p <\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8> ...  : \u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u6307\u5B9A\r\n";

    if (g_app.h_help_wnd && IsWindow(g_app.h_help_wnd)) {
        if (IsWindowVisible(g_app.h_help_wnd)) {
            ShowWindow(g_app.h_help_wnd, SW_HIDE);
            return;
        }
        ShowWindow(g_app.h_help_wnd, SW_SHOW);
        SetForegroundWindow(g_app.h_help_wnd);
        return;
    }

    if (!cls_reg) {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = help_wnd_proc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = L"HopNoteHelpClass";
        RegisterClassExW(&wc);
        cls_reg = 1;
    }

    {
        RECT mr;
        int x = 120, y = 120;
        if (g_app.hwnd && GetWindowRect(g_app.hwnd, &mr)) {
            x = mr.right - 470;
            y = mr.top + 64;
            if (x < 40) x = 40;
        }
        g_app.h_help_wnd = CreateWindowExW(
            WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"HopNoteHelpClass",
            L"HopNote \u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8 (F1 / Ctrl+Alt+H)",
            WS_OVERLAPPEDWINDOW,
            x, y, 470, 560,
            g_app.hwnd, NULL, hi, NULL);
    }
    if (!g_app.h_help_wnd) return;

    g_app.h_help_edit = CreateWindowExW(
        0, L"EDIT", k_text,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
        0, 0, 450, 520,
        g_app.h_help_wnd, NULL, hi, NULL);
    SendMessageW(g_app.h_help_edit, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
    g_app.orig_help_edit_proc = (WNDPROC)SetWindowLongPtrW(g_app.h_help_edit, GWLP_WNDPROC, (LONG_PTR)help_edit_sub_proc);
    {
        RECT rc;
        GetClientRect(g_app.h_help_wnd, &rc);
        MoveWindow(g_app.h_help_edit, 0, 0, rc.right - rc.left, rc.bottom - rc.top, TRUE);
    }
    ShowWindow(g_app.h_help_wnd, SW_SHOW);
    SetForegroundWindow(g_app.h_help_wnd);
    SetFocus(g_app.h_help_edit);
}

static void make_new_page_initial_body(wchar_t *out, size_t cap)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    _snwprintf(out, cap - 1, L"> \u4F5C\u6210: #%04d-%02d-%02d `%02d:%02d`\r\n\r\n",
               st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    out[cap - 1] = L'\0';
}

static void create_new_page_external_prompt(void)
{
    wchar_t title[CS_MAX_TITLE];
    int idx;
    title[0] = L'\0';
    if (g_app.h_srch)
        GetWindowTextW(g_app.h_srch, title, CS_MAX_TITLE);
    if (!title[0]) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        _snwprintf(title, CS_MAX_TITLE - 1, L"%04d-%02d-%02d %02d:%02d",
                   st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
        title[CS_MAX_TITLE - 1] = L'\0';
    }
    if (!prompt_text_dialog(g_app.hwnd,
                            L"\u65B0\u898F\u30DA\u30FC\u30B8\u3092\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u4F5C\u6210",
                            L"\u30DA\u30FC\u30B8\u30BF\u30A4\u30C8\u30EB (\u305D\u306E\u307E\u307E Enter \u3067\u4F5C\u6210\uFF06\u8D77\u52D5):",
                            title, CS_MAX_TITLE))
        return;

    flush_current_page();
    {
        wchar_t init_body[64];
        make_new_page_initial_body(init_body, 64);
        idx = cs_store_create_or_open(&g_app.store, title, init_body);
    }
    if (idx >= 0) {
        db_cache_record_save(&g_app.db, &g_app.store.pages[idx], NULL);
        refresh_query();
        refresh_tree();
        pad_refresh_order();
        open_page_in_external_editor(idx);
    }
}

static void duplicate_page_by_index(int src_idx)
{
    wchar_t new_title[CS_MAX_TITLE];
    const wchar_t *src_body;
    const wchar_t *rest = L"";
    int idx;

    if (src_idx < 0 || src_idx >= g_app.store.count) return;
    flush_current_page();

    _snwprintf(new_title, CS_MAX_TITLE - 1, L"%ls (\u30B3\u30D4\u30FC)", g_app.store.pages[src_idx].title);
    new_title[CS_MAX_TITLE - 1] = L'\0';
    if (!prompt_text_dialog(g_app.hwnd,
                            L"\u30DA\u30FC\u30B8\u3092\u8907\u88FD",
                            L"\u8907\u88FD\u5148\u306E\u30DA\u30FC\u30B8\u30BF\u30A4\u30C8\u30EB:",
                            new_title, CS_MAX_TITLE))
        return;

    src_body = g_app.store.pages[src_idx].body ? g_app.store.pages[src_idx].body : L"";
    {
        const wchar_t *p = src_body;
        while (*p && *p != L'\r' && *p != L'\n') p++;
        if (*p == L'\r' && p[1] == L'\n') p += 2;
        else if (*p == L'\r' || *p == L'\n') p++;
        rest = p;
    }

    idx = cs_store_create_or_open(&g_app.store, new_title, rest);
    if (idx >= 0) {
        size_t tlen = wcslen(new_title);
        size_t rlen = wcslen(rest);
        wchar_t *full = (wchar_t *)malloc((tlen + rlen + 4) * sizeof(wchar_t));
        if (full) {
            memcpy(full, new_title, tlen * sizeof(wchar_t));
            full[tlen] = L'\r';
            full[tlen + 1] = L'\n';
            memcpy(full + tlen + 2, rest, (rlen + 1) * sizeof(wchar_t));
            cs_store_save_page(&g_app.store, idx, full);
            db_cache_record_save(&g_app.db, &g_app.store.pages[idx], NULL);
            free(full);
        }
        refresh_query();
        refresh_tree();
        pad_refresh_order();
        open_page_by_index(idx, 1);
    }
}

static void move_page_to_project_idx(int page_idx, int proj_idx)
{
    wchar_t title_copy[CS_MAX_TITLE];
    wchar_t proj_name[64];
    wchar_t dst_dir[MAX_PATH * 2];
    int was_cur;

    if (page_idx < 0 || page_idx >= g_app.store.count) return;
    if (proj_idx < 0 || proj_idx >= g_app.proj_cnt) return;
    if (proj_idx == g_app.cur_proj) return;

    was_cur = (!g_app.on_home && g_app.cur_page == page_idx);
    if (was_cur) flush_current_page();

    wcsncpy(title_copy, g_app.store.pages[page_idx].title, CS_MAX_TITLE - 1);
    title_copy[CS_MAX_TITLE - 1] = L'\0';
    wcsncpy(proj_name, g_app.projects[proj_idx].name, 63);
    proj_name[63] = L'\0';
    wcsncpy(dst_dir, g_app.projects[proj_idx].dir, MAX_PATH * 2 - 1);
    dst_dir[MAX_PATH * 2 - 1] = L'\0';

    if (cs_store_move_page_to_project(&g_app.store, page_idx, dst_dir)) {
        wchar_t msg[256];
        db_cache_sync_store(&g_app.db, &g_app.store);
        if (was_cur) {
            g_app.dirty = 0;
            show_home();
        } else {
            refresh_query();
            refresh_tree();
        }
        pad_refresh_order();
        _snwprintf(msg, 255, L"\u300C%ls\u300D\u3092 [%ls] \u3078\u79FB\u52D5\u3057\u307E\u3057\u305F (\u753B\u50CF\u30FB\u6DFB\u4ED8\u3082\u540C\u68B1\u79FB\u52D5)", title_copy, proj_name);
        msg[255] = L'\0';
        SetWindowTextW(g_app.h_status, msg);
    }
}

static void append_move_to_project_submenu(HMENU parent)
{
    HMENU hSub;
    int i, added = 0;
    if (g_app.proj_cnt <= 1) return;
    hSub = CreatePopupMenu();
    for (i = 0; i < g_app.proj_cnt; i++) {
        if (i == g_app.cur_proj) continue;
        AppendMenuW(hSub, MF_STRING, (UINT_PTR)(IDM_MOVE_PROJ_BASE + i), g_app.projects[i].name);
        added++;
    }
    if (added > 0) {
        AppendMenuW(parent, MF_POPUP, (UINT_PTR)hSub, L"\u5225\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3078\u79FB\u52D5 (\u753B\u50CF\u3082\u79FB\u52D5)");
    } else {
        DestroyMenu(hSub);
    }
}

static int resolve_ext_editor_target_page(void)
{
    if (!g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count)
        return g_app.cur_page;
    if (g_app.grid_hover_page >= 0 && g_app.grid_hover_page < g_app.store.count)
        return g_app.grid_hover_page;
    if (g_app.h_tree && IsWindowVisible(g_app.h_tree)) {
        HTREEITEM hSel = TreeView_GetSelection(g_app.h_tree);
        if (hSel) {
            TVITEMW it;
            memset(&it, 0, sizeof(it));
            it.mask = TVIF_PARAM;
            it.hItem = hSel;
            if (TreeView_GetItem(g_app.h_tree, &it)) {
                int pidx = (int)it.lParam;
                if (pidx >= 0 && pidx < g_app.store.count) return pidx;
            }
        }
    }
    if (g_app.query_cnt > 0 && g_app.query_idx &&
        g_app.query_idx[0] >= 0 && g_app.query_idx[0] < g_app.store.count)
        return g_app.query_idx[0];
    return -1;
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

enum {
    TICO_PIN     = 0,
    TICO_RECENT  = 1,
    TICO_FOLDER  = 2,
    TICO_TAG     = 3,
    TICO_CAL     = 4,
    TICO_TRASH   = 5,
    TICO_DOC     = 6,
    TICO_DOC_DEL = 7,
    TICO_COUNT   = 8
};

static HIMAGELIST build_tree_image_list(void)
{
    HIMAGELIST iml = ImageList_Create(16, 16, ILC_COLOR24 | ILC_MASK, TICO_COUNT, 2);
    HDC sdc, mdc;
    HBITMAP bmp;
    HGDIOBJ old_bmp;
    COLORREF mask_col = RGB(255, 0, 255);
    HBRUSH br_mask;
    int i;
    if (!iml) return NULL;

    sdc = GetDC(NULL);
    mdc = CreateCompatibleDC(sdc);
    br_mask = CreateSolidBrush(mask_col);

    for (i = 0; i < TICO_COUNT; i++) {
        RECT r = { 0, 0, 16, 16 };
        bmp = CreateCompatibleBitmap(sdc, 16, 16);
        old_bmp = SelectObject(mdc, bmp);
        FillRect(mdc, &r, br_mask);

        if (i == TICO_PIN) {
            /* Gold star / pin */
            HBRUSH b = CreateSolidBrush(RGB(245, 180, 40));
            HPEN p = CreatePen(PS_SOLID, 1, RGB(180, 120, 15));
            HGDIOBJ ob = SelectObject(mdc, b), op = SelectObject(mdc, p);
            POINT pts[10] = {
                {8,1},{10,5},{14,6},{11,9},{12,14},
                {8,11},{4,14},{5,9},{2,6},{6,5}
            };
            Polygon(mdc, pts, 10);
            SelectObject(mdc, ob); SelectObject(mdc, op);
            DeleteObject(b); DeleteObject(p);
        } else if (i == TICO_RECENT) {
            /* Sky-blue clock */
            HBRUSH b = CreateSolidBrush(RGB(228, 244, 255));
            HPEN p = CreatePen(PS_SOLID, 1, RGB(45, 136, 215));
            HGDIOBJ ob = SelectObject(mdc, b), op = SelectObject(mdc, p);
            Ellipse(mdc, 2, 2, 14, 14);
            MoveToEx(mdc, 8, 4, NULL); LineTo(mdc, 8, 8); LineTo(mdc, 11, 9);
            SelectObject(mdc, ob); SelectObject(mdc, op);
            DeleteObject(b); DeleteObject(p);
        } else if (i == TICO_FOLDER) {
            /* Warm amber folder */
            HBRUSH b = CreateSolidBrush(RGB(246, 200, 82));
            HPEN p = CreatePen(PS_SOLID, 1, RGB(182, 134, 34));
            HGDIOBJ ob = SelectObject(mdc, b), op = SelectObject(mdc, p);
            POINT pts[6] = { {2,4},{6,4},{7,6},{14,6},{14,13},{2,13} };
            Polygon(mdc, pts, 6);
            SelectObject(mdc, ob); SelectObject(mdc, op);
            DeleteObject(b); DeleteObject(p);
        } else if (i == TICO_TAG) {
            /* Emerald tag */
            HBRUSH b = CreateSolidBrush(RGB(62, 186, 132));
            HPEN p = CreatePen(PS_SOLID, 1, RGB(34, 128, 88));
            HGDIOBJ ob = SelectObject(mdc, b), op = SelectObject(mdc, p);
            POINT pts[5] = { {2,3},{8,3},{14,9},{9,14},{2,8} };
            Polygon(mdc, pts, 5);
            SetPixel(mdc, 5, 6, RGB(255, 255, 255));
            SetPixel(mdc, 6, 6, RGB(255, 255, 255));
            SelectObject(mdc, ob); SelectObject(mdc, op);
            DeleteObject(b); DeleteObject(p);
        } else if (i == TICO_CAL) {
            /* Indigo calendar */
            HBRUSH bw = CreateSolidBrush(RGB(245, 248, 255));
            HBRUSH bh = CreateSolidBrush(RGB(92, 112, 224));
            HPEN p = CreatePen(PS_SOLID, 1, RGB(70, 88, 178));
            HGDIOBJ ob = SelectObject(mdc, bw), op = SelectObject(mdc, p);
            RECT hdr = { 2, 3, 14, 7 };
            Rectangle(mdc, 2, 3, 14, 14);
            FillRect(mdc, &hdr, bh);
            MoveToEx(mdc, 5, 2, NULL); LineTo(mdc, 5, 4);
            MoveToEx(mdc, 11, 2, NULL); LineTo(mdc, 11, 4);
            MoveToEx(mdc, 4, 9, NULL); LineTo(mdc, 12, 9);
            MoveToEx(mdc, 4, 11, NULL); LineTo(mdc, 10, 11);
            SelectObject(mdc, ob); SelectObject(mdc, op);
            DeleteObject(bw); DeleteObject(bh); DeleteObject(p);
        } else if (i == TICO_TRASH) {
            /* Coral/gray trash bin */
            HBRUSH b = CreateSolidBrush(RGB(224, 120, 112));
            HPEN p = CreatePen(PS_SOLID, 1, RGB(158, 66, 60));
            HGDIOBJ ob = SelectObject(mdc, b), op = SelectObject(mdc, p);
            Rectangle(mdc, 4, 5, 12, 14);
            MoveToEx(mdc, 3, 4, NULL); LineTo(mdc, 13, 4);
            MoveToEx(mdc, 6, 3, NULL); LineTo(mdc, 10, 3);
            MoveToEx(mdc, 6, 7, NULL); LineTo(mdc, 6, 12);
            MoveToEx(mdc, 9, 7, NULL); LineTo(mdc, 9, 12);
            SelectObject(mdc, ob); SelectObject(mdc, op);
            DeleteObject(b); DeleteObject(p);
        } else {
            /* Document page (active or deleted) */
            int del = (i == TICO_DOC_DEL);
            HBRUSH b = CreateSolidBrush(del ? RGB(210, 212, 218) : RGB(250, 252, 255));
            HPEN p = CreatePen(PS_SOLID, 1, del ? RGB(130, 134, 142) : RGB(90, 136, 198));
            HPEN pl = CreatePen(PS_SOLID, 1, del ? RGB(158, 162, 170) : RGB(156, 178, 206));
            HGDIOBJ ob = SelectObject(mdc, b), op = SelectObject(mdc, p);
            POINT pts[5] = { {3,2},{10,2},{13,5},{13,14},{3,14} };
            Polygon(mdc, pts, 5);
            MoveToEx(mdc, 10, 2, NULL); LineTo(mdc, 10, 5); LineTo(mdc, 13, 5);
            SelectObject(mdc, pl);
            MoveToEx(mdc, 5, 8, NULL); LineTo(mdc, 11, 8);
            MoveToEx(mdc, 5, 11, NULL); LineTo(mdc, 10, 11);
            SelectObject(mdc, ob); SelectObject(mdc, op);
            DeleteObject(b); DeleteObject(p); DeleteObject(pl);
        }

        SelectObject(mdc, old_bmp);
        ImageList_AddMasked(iml, bmp, mask_col);
        DeleteObject(bmp);
    }

    DeleteObject(br_mask);
    DeleteDC(mdc);
    ReleaseDC(NULL, sdc);
    return iml;
}

static void tree_norm_key(const wchar_t *text, wchar_t *out, size_t cap)
{
    size_t len;
    wcsncpy(out, text ? text : L"", cap - 1);
    out[cap - 1] = L'\0';
    len = wcslen(out);
    if (len > 3 && out[len - 1] == L')') {
        size_t k = len - 2;
        while (k > 0 && out[k] >= L'0' && out[k] <= L'9') k--;
        if (k > 1 && out[k] == L'(' && out[k - 1] == L' ') {
            out[k - 1] = L'\0';
        }
    }
}

typedef struct TreeExpList {
    wchar_t keys[64][128];
    int     cnt;
} TreeExpList;

static void tree_collect_expanded_rec(HTREEITEM h, TreeExpList *el)
{
    while (h && el->cnt < 64) {
        TVITEMW it;
        wchar_t buf[128];
        memset(&it, 0, sizeof(it));
        it.mask = TVIF_STATE | TVIF_TEXT | TVIF_PARAM;
        it.hItem = h;
        it.stateMask = TVIS_EXPANDED;
        it.pszText = buf;
        it.cchTextMax = 128;
        if (TreeView_GetItem(g_app.h_tree, &it)) {
            if (it.lParam == (LPARAM)-1 && (it.state & TVIS_EXPANDED)) {
                tree_norm_key(buf, el->keys[el->cnt], 128);
                el->cnt++;
            }
        }
        {
            HTREEITEM ch = TreeView_GetChild(g_app.h_tree, h);
            if (ch) tree_collect_expanded_rec(ch, el);
        }
        h = TreeView_GetNextSibling(g_app.h_tree, h);
    }
}

static int tree_was_expanded(const TreeExpList *el, const wchar_t *label)
{
    wchar_t key[128];
    int i;
    tree_norm_key(label, key, 128);
    for (i = 0; i < el->cnt; i++) {
        if (_wcsicmp(el->keys[i], key) == 0) return 1;
    }
    return 0;
}

static void tree_restore_expanded_rec(HTREEITEM h, const TreeExpList *el)
{
    while (h) {
        TVITEMW it;
        wchar_t buf[128];
        memset(&it, 0, sizeof(it));
        it.mask = TVIF_TEXT | TVIF_PARAM;
        it.hItem = h;
        it.pszText = buf;
        it.cchTextMax = 128;
        if (TreeView_GetItem(g_app.h_tree, &it) && it.lParam == (LPARAM)-1) {
            if (tree_was_expanded(el, buf))
                TreeView_Expand(g_app.h_tree, h, TVE_EXPAND);
        }
        {
            HTREEITEM ch = TreeView_GetChild(g_app.h_tree, h);
            if (ch) tree_restore_expanded_rec(ch, el);
        }
        h = TreeView_GetNextSibling(g_app.h_tree, h);
    }
}

static HTREEITEM tree_insert_item(HTREEITEM parent, const wchar_t *text, LPARAM lparam, int img_idx)
{
    TVINSERTSTRUCTW tvis;
    memset(&tvis, 0, sizeof(tvis));
    tvis.hParent = parent;
    tvis.hInsertAfter = TVI_LAST;
    tvis.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_IMAGE | TVIF_SELECTEDIMAGE;
    tvis.item.pszText = (LPWSTR)text;
    tvis.item.lParam = lparam;
    tvis.item.iImage = img_idx;
    tvis.item.iSelectedImage = img_idx;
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
    return tree_insert_item(parent, seg, (LPARAM)-1, TICO_FOLDER);
}

static void refresh_tree(void)
{
    int n, i, j, pin_cnt = 0;
    int *order;
    wchar_t lbl[160];
    HTREEITEM h_all;
    TreeGroup *tags = NULL; int tag_cnt = 0, tag_cap = 0;
    TreeGroup *months = NULL; int mon_cnt = 0, mon_cap = 0;
    TreeExpList exp_state;

    if (!g_app.h_tree || !IsWindow(g_app.h_tree)) return;

    memset(&exp_state, 0, sizeof(exp_state));
    if (g_app.tree_initialized) {
        tree_collect_expanded_rec(TreeView_GetRoot(g_app.h_tree), &exp_state);
    } else {
        /* First build only: expand "すべて" / "All" by default; keep other groups collapsed */
        wcscpy(exp_state.keys[exp_state.cnt++], TR(L"\u3059\u3079\u3066", L"All"));
        g_app.tree_initialized = 1;
    }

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
        _snwprintf(lbl, 159, L"%ls (%d)", TR(L"\u30D4\u30F3\u7559\u3081", L"Pinned"), pin_cnt);
        lbl[159] = L'\0';
        h_pin = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1, TICO_PIN);
        for (i = 0; i < n; i++) {
            int pidx = order[i];
            if (g_app.store.pages[pidx].pinned)
                tree_insert_item(h_pin, g_app.store.pages[pidx].title, (LPARAM)pidx, TICO_DOC);
        }
    }

    /* 1b. Recently Accessed */
    {
        int rec[20];
        int rcnt = cs_store_get_recent_accessed(&g_app.store, rec, 20);
        if (rcnt > 0) {
            HTREEITEM h_rec;
            _snwprintf(lbl, 159, L"%ls (%d)", TR(L"\u6700\u8FD1\u898B\u305F\u30DA\u30FC\u30B8", L"Recent"), rcnt);
            lbl[159] = L'\0';
            h_rec = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1, TICO_RECENT);
            for (i = 0; i < rcnt; i++) {
                tree_insert_item(h_rec, g_app.store.pages[rec[i]].title, (LPARAM)rec[i], TICO_DOC);
            }
        }
    }

    /* 2. All pages with '/' hierarchy */
    _snwprintf(lbl, 159, L"%ls (%d)", TR(L"\u3059\u3079\u3066", L"All"), n);
    lbl[159] = L'\0';
    h_all = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1, TICO_FOLDER);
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
        tree_insert_item(parent, cur[0] ? cur : p->title, (LPARAM)pidx, TICO_DOC);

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

    /* 3. Tags */
    if (tag_cnt > 0) {
        HTREEITEM h_tags;
        qsort(tags, (size_t)tag_cnt, sizeof(TreeGroup), cmp_tree_group_asc);
        _snwprintf(lbl, 159, L"%ls (%d)", TR(L"\u30BF\u30B0\u5225", L"Tags"), tag_cnt);
        lbl[159] = L'\0';
        h_tags = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1, TICO_TAG);
        for (i = 0; i < tag_cnt; i++) {
            HTREEITEM ht;
            _snwprintf(lbl, 159, L"#%ls (%d)", tags[i].key, tags[i].cnt);
            lbl[159] = L'\0';
            ht = tree_insert_item(h_tags, lbl, (LPARAM)-1, TICO_TAG);
            for (j = 0; j < tags[i].cnt; j++) {
                int pidx = tags[i].pages[j];
                tree_insert_item(ht, g_app.store.pages[pidx].title, (LPARAM)pidx, TICO_DOC);
            }
            free(tags[i].pages);
        }
        free(tags);
    }

    /* 4. Months */
    if (mon_cnt > 0) {
        HTREEITEM h_mons;
        qsort(months, (size_t)mon_cnt, sizeof(TreeGroup), cmp_tree_group_desc);
        _snwprintf(lbl, 159, L"%ls (%d)", TR(L"\u66F4\u65B0\u6708\u5225", L"By Month"), mon_cnt);
        lbl[159] = L'\0';
        h_mons = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1, TICO_CAL);
        for (i = 0; i < mon_cnt; i++) {
            HTREEITEM hm;
            _snwprintf(lbl, 159, L"%ls (%d)", months[i].key, months[i].cnt);
            lbl[159] = L'\0';
            hm = tree_insert_item(h_mons, lbl, (LPARAM)-1, TICO_CAL);
            for (j = 0; j < months[i].cnt; j++) {
                int pidx = months[i].pages[j];
                tree_insert_item(hm, g_app.store.pages[pidx].title, (LPARAM)pidx, TICO_DOC);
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
                h_tr = tree_insert_item(TVI_ROOT, lbl, (LPARAM)-1, TICO_TRASH);
                for (i = 0; i < rcnt; i++) {
                    if (_wcsicmp(revs[i].reason, L"delete") == 0 &&
                        cs_store_find(&g_app.store, revs[i].title) < 0) {
                        tree_insert_item(h_tr, revs[i].title, (LPARAM)(-(1000 + (INT_PTR)revs[i].id)), TICO_DOC_DEL);
                    }
                }
            }
            free(revs);
        }
    }

    tree_restore_expanded_rec(TreeView_GetRoot(g_app.h_tree), &exp_state);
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
    nid.hIcon = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDI_APP_ICON),
                                  IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    if (!nid.hIcon) nid.hIcon = LoadIconW(NULL, IDI_APPLICATION);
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
    AppendMenuW(hm, MF_STRING, IDM_TRAY_SHOW,  TR(L"HopNote \u3092\u8868\u793A", L"Show HopNote"));
    AppendMenuW(hm, MF_STRING, IDM_VIEW_PAD,   TR(L"\u7D19\u675F\u4ED8\u7B8B\u3092\u8868\u793A (Ctrl+Alt+S)", L"Show Sticky Pad (Ctrl+Alt+S)"));
    AppendMenuW(hm, MF_STRING, IDM_TRAY_SNIP,  TR(L"\u5B9A\u578B\u6587\u30B9\u30CB\u30DA\u30C3\u30C8\u767A\u884C (Ctrl+Alt+I)", L"Insert Snippet (Ctrl+Alt+I)"));
    AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hm, MF_STRING, IDM_CLIP_SCRAP, TR(L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u304B\u3089\u65B0\u898F\u30E1\u30E2 (Ctrl+Alt+V)", L"New Note from Clipboard (Ctrl+Alt+V)"));
    AppendMenuW(hm, MF_STRING | (g_app.clip_watch ? MF_CHECKED : 0), IDM_CLIP_WATCH,
                TR(L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u81EA\u52D5\u76E3\u8996 (Ctrl+C \u3067\u81EA\u52D5\u53D6\u8FBC)",
                   L"Auto-Watch Clipboard (Capture on Ctrl+C)"));
    AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hm, MF_STRING, IDM_TRAY_EXIT,  TR(L"\u7D42\u4E86", L"Exit"));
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
    wchar_t buf[128];
    const wchar_t *pname = (g_app.cur_proj >= 0 && g_app.cur_proj < g_app.proj_cnt)
                           ? g_app.projects[g_app.cur_proj].name : L"";
    if (!g_app.h_pad_stat) return;
    if (g_app.pad_is_new) {
        _snwprintf(buf, 127, L"[%ls] %ls\u25BE", pname, TR(L"\u65B0\u898F", L"New"));
    } else if (g_app.pad_order_cnt > 0 && g_app.pad_pos >= 0 && g_app.pad_pos < g_app.pad_order_cnt) {
        _snwprintf(buf, 127, L"[%ls] %d/%d\u25BE", pname, g_app.pad_pos + 1, g_app.pad_order_cnt);
    } else {
        _snwprintf(buf, 127, L"[%ls] 0/0\u25BE", pname);
    }
    buf[127] = L'\0';
    SetWindowTextW(g_app.h_pad_stat, buf);
}

static void pad_layout(HWND hwnd);

static void pad_load_current(void)
{
    if (!g_app.h_pad_edit) return;
    g_app.pad_scroll = 0;
    if (g_app.pad_is_new) {
        g_app.pad_edit_mode = 1;
        SetWindowTextW(g_app.h_pad_edit, L"");
        SetWindowTextW(g_app.h_pad_wnd, L"HopNote \u7D19\u675F\u4ED8\u7B8B - \u65B0\u898F");
    } else if (g_app.pad_order && g_app.pad_pos >= 0 && g_app.pad_pos < g_app.pad_order_cnt) {
        int pidx = g_app.pad_order[g_app.pad_pos];
        g_app.pad_edit_mode = 0;
        if (pidx >= 0 && pidx < g_app.store.count) {
            wchar_t wt[300];
            SetWindowTextW(g_app.h_pad_edit, g_app.store.pages[pidx].body ? g_app.store.pages[pidx].body : L"");
            _snwprintf(wt, 299, L"\u7D19\u675F - %ls", g_app.store.pages[pidx].title);
            wt[299] = L'\0';
            SetWindowTextW(g_app.h_pad_wnd, wt);
        }
    }
    pad_update_stat();
    if (g_app.h_pad_wnd && IsWindow(g_app.h_pad_wnd)) {
        pad_layout(g_app.h_pad_wnd);
        InvalidateRect(g_app.h_pad_wnd, NULL, TRUE);
    }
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
    if (g_app.pad_sort == 5) {
        /* howm reminder priority order (deduplicated by page, filtered by pad_query if set) */
        CsReminder *rems = (CsReminder *)malloc(MAX_HOWM_ITEMS * sizeof(CsReminder));
        int *qmatch = NULL;
        int qcnt = 0;
        g_app.pad_order_cnt = 0;
        if (g_app.pad_query[0] && n > 0) {
            qmatch = (int *)malloc((size_t)n * sizeof(int));
            if (qmatch)
                qcnt = cs_store_query(&g_app.store, g_app.pad_query, CS_SORT_UPDATED, qmatch, n);
        }
        if (rems) {
            int rcnt = cs_store_collect_reminders(&g_app.store, 0, rems, MAX_HOWM_ITEMS);
            int i, j;
            for (i = 0; i < rcnt && g_app.pad_order_cnt < n; i++) {
                int pidx = rems[i].page_idx;
                int dup = 0;
                if (pidx < 0 || pidx >= n) continue;
                if (qmatch) {
                    int ok = 0;
                    for (j = 0; j < qcnt; j++) { if (qmatch[j] == pidx) { ok = 1; break; } }
                    if (!ok) continue;
                }
                for (j = 0; j < g_app.pad_order_cnt; j++) {
                    if (g_app.pad_order[j] == pidx) { dup = 1; break; }
                }
                if (!dup) g_app.pad_order[g_app.pad_order_cnt++] = pidx;
            }
            free(rems);
        }
        free(qmatch);
    } else {
        g_app.pad_order_cnt = cs_store_query(&g_app.store, g_app.pad_query, g_app.pad_sort, g_app.pad_order, n > 0 ? n : 1);
    }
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
        if (*p == L'#') {
            const wchar_t *hp = p;
            while (*hp == L'#') hp++;
            if (*hp == L' ' || *hp == L'\t') {
                while (*hp == L' ' || *hp == L'\t') hp++;
                p = hp;
            }
        }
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
        {
            int existing = cs_store_find(&g_app.store, title);
            if (existing >= 0 && existing < g_app.store.count) {
                /* Append to existing page with separator & timestamp instead of overwriting */
                const wchar_t *old_b = g_app.store.pages[existing].body ? g_app.store.pages[existing].body : L"";
                const wchar_t *rest = txt;
                wchar_t sep[64];
                size_t olen = wcslen(old_b), slen, rlen;
                wchar_t *merged;
                while (*rest == L' ' || *rest == L'\t' || *rest == L'\r' || *rest == L'\n') rest++;
                while (*rest && *rest != L'\r' && *rest != L'\n') rest++;
                while (*rest == L'\r' || *rest == L'\n') rest++;
                if (!*rest) rest = txt;
                _snwprintf(sep, 63, L"\r\n\r\n---\r\n> %04d-%02d-%02d %02d:%02d\r\n",
                           st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
                sep[63] = L'\0';
                slen = wcslen(sep);
                rlen = wcslen(rest);
                merged = (wchar_t *)malloc((olen + slen + rlen + 4) * sizeof(wchar_t));
                if (merged) {
                    wchar_t *old_copy = _wcsdup(old_b);
                    memcpy(merged, old_b, olen * sizeof(wchar_t));
                    memcpy(merged + olen, sep, slen * sizeof(wchar_t));
                    memcpy(merged + olen + slen, rest, (rlen + 1) * sizeof(wchar_t));
                    cs_store_save_page(&g_app.store, existing, merged);
                    if (!g_app.store.is_vault)
                        db_cache_record_save(&g_app.db, &g_app.store.pages[existing], old_copy);
                    free(old_copy);
                    free(merged);
                    if (!g_app.on_home && g_app.cur_page == existing)
                        open_page_by_index(existing, 0);
                    refresh_query();
                    refresh_tree();
                    pad_refresh_order();
                    if (start_new_after) {
                        g_app.pad_is_new = 1;
                        pad_load_current();
                        SetWindowTextW(g_app.h_pad_stat, TR(L"\u65E2\u5B58\u30DA\u30FC\u30B8\u306B\u8FFD\u8A18\u3057\u307E\u3057\u305F!", L"Appended to existing!"));
                    } else {
                        int k;
                        g_app.pad_is_new = 0;
                        g_app.pad_pos = 0;
                        for (k = 0; k < g_app.pad_order_cnt; k++) {
                            if (g_app.pad_order[k] == existing) { g_app.pad_pos = k; break; }
                        }
                        pad_load_current();
                    }
                }
            } else {
                idx = cs_store_create_or_open(&g_app.store, title, txt);
                if (idx >= 0) {
                    cs_store_save_page(&g_app.store, idx, txt);
                    if (!g_app.store.is_vault)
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

static void pad_insert_howm_kind(wchar_t kind)
{
    SYSTEMTIME st;
    wchar_t buf[32];
    int switched = 0;
    if (!g_app.h_pad_edit) return;
    if (!g_app.pad_edit_mode) {
        g_app.pad_edit_mode = 1;
        pad_layout(g_app.h_pad_wnd);
        InvalidateRect(g_app.h_pad_wnd, NULL, TRUE);
        if (g_app.h_pad_top) InvalidateRect(g_app.h_pad_top, NULL, FALSE);
        switched = 1;
    }
    GetLocalTime(&st);
    _snwprintf(buf, 31, L"[%04d-%02d-%02d]%lc ", st.wYear, st.wMonth, st.wDay, kind);
    buf[31] = L'\0';
    SetFocus(g_app.h_pad_edit);
    if (switched) {
        int len = GetWindowTextLengthW(g_app.h_pad_edit);
        SendMessageW(g_app.h_pad_edit, EM_SETSEL, (WPARAM)len, (LPARAM)len);
        if (len > 0) {
            wchar_t tail[4] = L"";
            wchar_t *tmp = (wchar_t *)malloc((size_t)(len + 2) * sizeof(wchar_t));
            if (tmp) {
                GetWindowTextW(g_app.h_pad_edit, tmp, len + 1);
                if (tmp[len - 1] != L'\n' && tmp[len - 1] != L'\r')
                    wcscpy(tail, L"\r\n");
                free(tmp);
            }
            if (tail[0]) SendMessageW(g_app.h_pad_edit, EM_REPLACESEL, TRUE, (LPARAM)tail);
        }
    }
    SendMessageW(g_app.h_pad_edit, EM_REPLACESEL, TRUE, (LPARAM)buf);
}

static void pad_update_title_tooltip(HWND hwnd)
{
    TOOLINFOW ti;
    RECT rc, tr;
    wchar_t tbuf[CS_MAX_TITLE] = L"";
    if (!g_app.h_pad_tt || !IsWindow(g_app.h_pad_tt) || !hwnd || !IsWindow(hwnd)) return;
    GetClientRect(hwnd, &rc);
    SetRectEmpty(&tr);
    if (!g_app.pad_edit_mode && !g_app.pad_is_new && g_app.pad_order &&
        g_app.pad_pos >= 0 && g_app.pad_pos < g_app.pad_order_cnt) {
        int pidx = g_app.pad_order[g_app.pad_pos];
        if (pidx >= 0 && pidx < g_app.store.count && g_app.store.pages[pidx].title[0]) {
            int hdr_h = g_app.pad_minimal ? 26 : 42;
            int srch_h = (!g_app.pad_minimal && g_app.pad_srch_open) ? 26 : 0;
            int r_top = hdr_h + srch_h + 2;
            int r_bot = rc.bottom - 10;
            int ty = r_top + 16 - g_app.pad_scroll;
            int ttop = ty < r_top ? r_top : ty;
            int tbot = (ty + 36) > r_bot ? r_bot : (ty + 36);
            if (tbot > ttop && rc.right > 32) {
                SetRect(&tr, 16, ttop, rc.right - 16, tbot);
                wcsncpy(tbuf, g_app.store.pages[pidx].title, CS_MAX_TITLE - 1);
                tbuf[CS_MAX_TITLE - 1] = L'\0';
            }
        }
    }
    memset(&ti, 0, sizeof(ti));
    ti.cbSize = sizeof(ti);
    ti.hwnd = hwnd;
    ti.uId = 9001;
    ti.rect = tr;
    ti.lpszText = tbuf;
    SendMessageW(g_app.h_pad_tt, TTM_NEWTOOLRECTW, 0, (LPARAM)&ti);
    SendMessageW(g_app.h_pad_tt, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
}

static LRESULT CALLBACK pad_edit_sub_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_KEYDOWN) {
        if ((GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000) && wParam == 'D') {
            pad_insert_howm_kind(L'+');
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000) && wParam == 'T') {
            show_howm_window();
            return 0;
        }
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
            if (!g_app.pad_is_new) {
                pad_save_and_drop(0);
                g_app.pad_edit_mode = 0;
                pad_layout(g_app.h_pad_wnd);
                InvalidateRect(g_app.h_pad_wnd, NULL, TRUE);
                SetFocus(g_app.h_pad_wnd);
            } else {
                ShowWindow(g_app.h_pad_wnd, SW_HIDE);
            }
            return 0;
        }
    }
    if (msg == WM_SYSKEYDOWN) {
        if (wParam == VK_LEFT)  { SendMessageW(g_app.h_pad_wnd, WM_COMMAND, IDC_PAD_PREV, 0); return 0; }
        if (wParam == VK_RIGHT) { SendMessageW(g_app.h_pad_wnd, WM_COMMAND, IDC_PAD_NEXT, 0); return 0; }
    }
    return CallWindowProcW(g_app.orig_pad_edit_proc, hwnd, msg, wParam, lParam);
}

typedef struct PadPalette {
    COLORREF accent;
    COLORREF header;
    COLORREF body;
    COLORREF text;
    COLORREF border;
    COLORREF fold;
    COLORREF stack1;
    COLORREF stack2;
} PadPalette;

static const PadPalette g_pad_palettes[6] = {
    /* 0: Warm Cream (Classic Sticky Yellow) */
    { RGB(217, 167, 38),  RGB(246, 230, 146), RGB(255, 248, 200), RGB(42, 36, 22),   RGB(205, 184, 108), RGB(230, 208, 122), RGB(242, 230, 170), RGB(226, 212, 148) },
    /* 1: Mint Paper */
    { RGB(47, 158, 104),  RGB(192, 235, 214), RGB(228, 248, 237), RGB(24, 44, 34),   RGB(145, 204, 176), RGB(166, 222, 195), RGB(206, 238, 221), RGB(184, 224, 204) },
    /* 2: Sky Note */
    { RGB(47, 125, 209),  RGB(194, 223, 250), RGB(229, 242, 254), RGB(22, 36, 54),   RGB(148, 188, 228), RGB(170, 208, 244), RGB(208, 230, 250), RGB(186, 216, 244) },
    /* 3: Sakura */
    { RGB(214, 90, 134),  RGB(248, 208, 221), RGB(253, 235, 241), RGB(50, 26, 36),   RGB(224, 168, 188), RGB(238, 186, 204), RGB(246, 218, 228), RGB(234, 198, 212) },
    /* 4: Charcoal Dark (Modern Dark Sticky) */
    { RGB(90, 169, 255),  RGB(28, 32, 41),    RGB(38, 43, 54),    RGB(232, 236, 244),RGB(66, 74, 92),    RGB(56, 64, 80),    RGB(30, 34, 43),    RGB(22, 26, 33) },
    /* 5: Kraft Slate */
    { RGB(156, 107, 59),  RGB(226, 206, 184), RGB(243, 231, 216), RGB(44, 33, 23),   RGB(192, 168, 142), RGB(212, 188, 162), RGB(232, 216, 198), RGB(216, 198, 178) },
};

static const PadPalette *pad_cur_palette(void)
{
    int idx = g_app.pad_color;
    if (idx < 0 || idx > 5) idx = 0;
    return &g_pad_palettes[idx];
}

static void pad_apply_style(HWND hwnd)
{
    const PadPalette *pal = pad_cur_palette();
    BYTE alpha = (g_app.pad_alpha == 0) ? 255 : ((g_app.pad_alpha == 1) ? 238 : 208);
    if (g_app.hbr_pad_hdr)  DeleteObject(g_app.hbr_pad_hdr);
    if (g_app.hbr_pad_body) DeleteObject(g_app.hbr_pad_body);
    g_app.hbr_pad_hdr  = CreateSolidBrush(pal->header);
    g_app.hbr_pad_body = CreateSolidBrush(pal->body);
    if (hwnd && IsWindow(hwnd)) {
        HWND btns[] = {
            g_app.h_pad_prev, g_app.h_pad_next, g_app.h_pad_new, g_app.h_pad_drop,
            g_app.h_pad_srch_btn, g_app.h_pad_sort, g_app.h_pad_col, g_app.h_pad_alp,
            g_app.h_pad_top, g_app.h_pad_cls, g_app.h_pad_srch_clr, g_app.h_pad_srch_hist,
            g_app.h_pad_stat, g_app.h_pad_edit
        };
        int bi;
        SetLayeredWindowAttributes(hwnd, 0, alpha, LWA_ALPHA);
        InvalidateRect(hwnd, NULL, TRUE);
        for (bi = 0; bi < (int)(sizeof(btns) / sizeof(btns[0])); bi++) {
            if (btns[bi] && IsWindow(btns[bi]))
                InvalidateRect(btns[bi], NULL, TRUE);
        }
    }
}

static void pad_layout(HWND hwnd)
{
    RECT rc;
    int cw, ch;
    int hdr_h = g_app.pad_minimal ? 26 : 42;
    int srch_h = (!g_app.pad_minimal && g_app.pad_srch_open) ? 26 : 0;
    int body_top = hdr_h + srch_h;
    int btn_y = 14;
    int stat_x = 154;
    int right_x;
    int show = g_app.pad_minimal ? SW_HIDE : SW_SHOW;
    GetClientRect(hwnd, &rc);
    cw = rc.right - rc.left;
    ch = rc.bottom - rc.top;
    right_x = cw - 6;

    ShowWindow(g_app.h_pad_prev, show);
    ShowWindow(g_app.h_pad_next, show);
    ShowWindow(g_app.h_pad_new,  show);
    ShowWindow(g_app.h_pad_drop, show);
    if (g_app.h_pad_srch_btn) ShowWindow(g_app.h_pad_srch_btn, show);
    if (g_app.h_pad_sort)     ShowWindow(g_app.h_pad_sort, show);
    ShowWindow(g_app.h_pad_cls,  SW_HIDE);
    ShowWindow(g_app.h_pad_top,  show);
    ShowWindow(g_app.h_pad_alp,  SW_HIDE);
    ShowWindow(g_app.h_pad_col,  SW_HIDE);
    ShowWindow(g_app.h_pad_stat, show);
    if (g_app.h_pad_srch_edit) {
        int sshow = (srch_h > 0) ? SW_SHOW : SW_HIDE;
        ShowWindow(g_app.h_pad_srch_edit, sshow);
        if (g_app.h_pad_srch_clr)  ShowWindow(g_app.h_pad_srch_clr, sshow);
        if (g_app.h_pad_srch_hist) ShowWindow(g_app.h_pad_srch_hist, sshow);
        if (srch_h > 0) {
            int ew = cw - 16 - 44;
            if (ew < 60) ew = 60;
            MoveWindow(g_app.h_pad_srch_edit, 8, hdr_h + 2, ew, 22, TRUE);
            if (g_app.h_pad_srch_clr)  MoveWindow(g_app.h_pad_srch_clr,  8 + ew + 2,  hdr_h + 2, 20, 22, TRUE);
            if (g_app.h_pad_srch_hist) MoveWindow(g_app.h_pad_srch_hist, 8 + ew + 24, hdr_h + 2, 20, 22, TRUE);
        }
    }

    if (!g_app.pad_minimal) {
        MoveWindow(g_app.h_pad_prev, 6,  btn_y, 22, 22, TRUE);
        MoveWindow(g_app.h_pad_next, 30, btn_y, 22, 22, TRUE);
        MoveWindow(g_app.h_pad_new,  54, btn_y, 22, 22, TRUE);
        MoveWindow(g_app.h_pad_drop, 78, btn_y, 22, 22, TRUE);
        if (g_app.h_pad_srch_btn) MoveWindow(g_app.h_pad_srch_btn, 102, btn_y, 22, 22, TRUE);
        if (g_app.h_pad_sort)     MoveWindow(g_app.h_pad_sort,     126, btn_y, 22, 22, TRUE);

        MoveWindow(g_app.h_pad_top, right_x - 22, btn_y, 22, 22, TRUE); right_x -= 26;

        MoveWindow(g_app.h_pad_stat, stat_x, btn_y + 3,
                   right_x - stat_x > 24 ? right_x - stat_x : 24, 18, TRUE);
    }
    ShowWindow(g_app.h_pad_edit, g_app.pad_edit_mode ? SW_SHOW : SW_HIDE);
    {
        int body_bot = ch - 10;
        if (g_app.pad_howm_split && (body_bot - body_top) > 130) {
            int split_h = (body_bot - body_top) * 44 / 100;
            int split_y;
            if (split_h < 76) split_h = 76;
            if (split_h > (body_bot - body_top) - 56) split_h = (body_bot - body_top) - 56;
            split_y = body_bot - split_h;
            SetRect(&g_app.pad_howm_rc, 6, split_y + 1, cw - 4, body_bot);
            body_bot = split_y - 2;
        } else {
            SetRectEmpty(&g_app.pad_howm_rc);
        }
        if (g_app.pad_edit_mode) {
            MoveWindow(g_app.h_pad_edit, 8, body_top + 2,
                       cw - 16 > 40 ? cw - 16 : 40,
                       body_bot - body_top - 4 > 40 ? body_bot - body_top - 4 : 40, TRUE);
        }
    }
    pad_update_title_tooltip(hwnd);
}

static void pad_draw_pushpin(HDC hdc, int cx, int cy, int pinned)
{
    HPEN p_sh, p_pin, op;
    HBRUSH b_sh, b_head, b_hi, ob;

    /* Shadow on paper */
    p_sh = CreatePen(PS_SOLID, 1, RGB(120, 110, 95));
    b_sh = CreateSolidBrush(RGB(130, 120, 105));
    op = SelectObject(hdc, p_sh);
    ob = SelectObject(hdc, b_sh);
    Ellipse(hdc, cx - 4, cy - 2, cx + 8, cy + 8);
    SelectObject(hdc, op);
    SelectObject(hdc, ob);
    DeleteObject(p_sh);
    DeleteObject(b_sh);

    /* Pin head (bright crimson when pinned on top, muted slate when unpinned) */
    p_pin  = CreatePen(PS_SOLID, 1, pinned ? RGB(150, 28, 36) : RGB(115, 122, 134));
    b_head = CreateSolidBrush(pinned ? RGB(224, 58, 66) : RGB(168, 175, 186));
    op = SelectObject(hdc, p_pin);
    ob = SelectObject(hdc, b_head);
    Ellipse(hdc, cx - 7, cy - 7, cx + 7, cy + 7);
    SelectObject(hdc, op);
    SelectObject(hdc, ob);
    DeleteObject(p_pin);
    DeleteObject(b_head);

    /* Glossy highlight dot */
    b_hi = CreateSolidBrush(pinned ? RGB(255, 185, 188) : RGB(225, 230, 236));
    op = SelectObject(hdc, GetStockObject(NULL_PEN));
    ob = SelectObject(hdc, b_hi);
    Ellipse(hdc, cx - 4, cy - 5, cx + 1, cy);
    SelectObject(hdc, op);
    SelectObject(hdc, ob);
    DeleteObject(b_hi);
}

static int is_supported_img_ext(const wchar_t *path);

static const wchar_t *pad_current_doc_name(void)
{
    if (!g_app.pad_is_new && g_app.pad_order &&
        g_app.pad_pos >= 0 && g_app.pad_pos < g_app.pad_order_cnt) {
        int pidx = g_app.pad_order[g_app.pad_pos];
        if (pidx >= 0 && pidx < g_app.store.count)
            return g_app.store.pages[pidx].filename;
    }
    return NULL;
}

static void pad_insert_dropped_text(const wchar_t *tok)
{
    if (!tok || !tok[0]) return;
    if (g_app.pad_edit_mode && g_app.h_pad_edit) {
        SendMessageW(g_app.h_pad_edit, EM_REPLACESEL, TRUE, (LPARAM)tok);
        return;
    }
    if (!g_app.pad_is_new && g_app.pad_order &&
        g_app.pad_pos >= 0 && g_app.pad_pos < g_app.pad_order_cnt) {
        int pidx = g_app.pad_order[g_app.pad_pos];
        if (pidx >= 0 && pidx < g_app.store.count) {
            const wchar_t *old_b = g_app.store.pages[pidx].body ? g_app.store.pages[pidx].body : L"";
            size_t olen = wcslen(old_b);
            size_t tlen = wcslen(tok);
            int need_nl = (olen > 0 && old_b[olen - 1] != L'\n' && old_b[olen - 1] != L'\r');
            wchar_t *nb = (wchar_t *)malloc((olen + tlen + 6) * sizeof(wchar_t));
            if (nb) {
                wchar_t *old_copy = _wcsdup(old_b);
                size_t pos = 0;
                if (olen > 0) {
                    memcpy(nb, old_b, olen * sizeof(wchar_t));
                    pos = olen;
                }
                if (need_nl) {
                    nb[pos++] = L'\r';
                    nb[pos++] = L'\n';
                }
                memcpy(nb + pos, tok, (tlen + 1) * sizeof(wchar_t));
                cs_store_save_page(&g_app.store, pidx, nb);
                if (!g_app.store.is_vault)
                    db_cache_record_save(&g_app.db, &g_app.store.pages[pidx], old_copy);
                free(old_copy);
                free(nb);
                if (!g_app.on_home && g_app.cur_page == pidx)
                    open_page_by_index(pidx, 0);
                refresh_query();
                refresh_tree();
                pad_load_current();
                if (g_app.h_pad_wnd) InvalidateRect(g_app.h_pad_wnd, NULL, FALSE);
            }
        }
    } else if (g_app.h_pad_edit) {
        g_app.pad_edit_mode = 1;
        pad_layout(g_app.h_pad_wnd);
        SendMessageW(g_app.h_pad_edit, EM_REPLACESEL, TRUE, (LPARAM)tok);
    }
}

static void pad_handle_hdrop(HDROP hd)
{
    UINT n, i;
    int force_path = ((GetKeyState(VK_CONTROL) | GetKeyState(VK_MENU)) & 0x8000) ? 1 : 0;
    if (!hd) return;
    n = DragQueryFileW(hd, 0xFFFFFFFF, NULL, 0);
    for (i = 0; i < n; i++) {
        wchar_t fpath[MAX_PATH * 2];
        if (DragQueryFileW(hd, i, fpath, MAX_PATH * 2) > 0) {
            DWORD attr = GetFileAttributesW(fpath);
            const wchar_t *ext = wcsrchr(fpath, L'.');
            if (!force_path && (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY)) &&
                is_supported_img_ext(fpath)) {
                wchar_t rel[MAX_PATH];
                if (cs_store_copy_asset_file(&g_app.store, pad_current_doc_name(), fpath, rel, MAX_PATH)) {
                    wchar_t ins[MAX_PATH + 16];
                    if (g_app.store.default_ext == CS_EXT_MD)
                        _snwprintf(ins, MAX_PATH + 15, L"![](%ls)\r\n", rel);
                    else
                        _snwprintf(ins, MAX_PATH + 15, L"[%ls]\r\n", rel);
                    ins[MAX_PATH + 15] = L'\0';
                    pad_insert_dropped_text(ins);
                }
            } else if (!force_path && ext && _wcsicmp(ext, L".url") == 0) {
                wchar_t url[2048] = L"";
                GetPrivateProfileStringW(L"InternetShortcut", L"URL", L"", url, 2048, fpath);
                if (url[0]) {
                    const wchar_t *base = wcsrchr(fpath, L'\\');
                    wchar_t title[256] = L"";
                    wchar_t ins[2400];
                    base = base ? base + 1 : fpath;
                    if (ext > base) {
                        size_t tl = (size_t)(ext - base);
                        if (tl > 255) tl = 255;
                        memcpy(title, base, tl * sizeof(wchar_t));
                        title[tl] = L'\0';
                    }
                    if (title[0])
                        _snwprintf(ins, 2399, L"[%ls](%ls)\r\n", title, url);
                    else
                        _snwprintf(ins, 2399, L"[%ls]\r\n", url);
                    ins[2399] = L'\0';
                    pad_insert_dropped_text(ins);
                } else {
                    wchar_t ins[MAX_PATH * 2 + 16];
                    _snwprintf(ins, MAX_PATH * 2 + 15, L"[%ls]\r\n", fpath);
                    ins[MAX_PATH * 2 + 15] = L'\0';
                    pad_insert_dropped_text(ins);
                }
            } else {
                wchar_t ins[MAX_PATH * 2 + 16];
                _snwprintf(ins, MAX_PATH * 2 + 15, L"[%ls]\r\n", fpath);
                ins[MAX_PATH * 2 + 15] = L'\0';
                pad_insert_dropped_text(ins);
            }
        }
    }
}

static void pad_handle_dropped_url_or_text(const wchar_t *url, const wchar_t *text)
{
    if (url && url[0]) {
        wchar_t ubuf[2048];
        size_t ui = 0, ul = wcslen(url);
        while (ui < ul && (url[ui] == L' ' || url[ui] == L'\t' || url[ui] == L'\r' || url[ui] == L'\n')) ui++;
        while (ul > ui && (url[ul - 1] == L' ' || url[ul - 1] == L'\t' || url[ul - 1] == L'\r' || url[ul - 1] == L'\n')) ul--;
        if (ul > ui) {
            size_t cl = ul - ui;
            wchar_t ins[2400];
            wchar_t tbuf[256] = L"";
            if (cl > 2047) cl = 2047;
            memcpy(ubuf, url + ui, cl * sizeof(wchar_t));
            ubuf[cl] = L'\0';
            if (text && text[0]) {
                size_t ti = 0, tl = wcslen(text);
                while (ti < tl && (text[ti] == L' ' || text[ti] == L'\t' || text[ti] == L'\r' || text[ti] == L'\n')) ti++;
                while (tl > ti && (text[tl - 1] == L' ' || text[tl - 1] == L'\t' || text[tl - 1] == L'\r' || text[tl - 1] == L'\n')) tl--;
                if (tl > ti && tl - ti < 255) {
                    size_t k;
                    int has_nl = 0;
                    for (k = ti; k < tl; k++) {
                        if (text[k] == L'\r' || text[k] == L'\n') { has_nl = 1; break; }
                    }
                    if (!has_nl) {
                        memcpy(tbuf, text + ti, (tl - ti) * sizeof(wchar_t));
                        tbuf[tl - ti] = L'\0';
                        if (_wcsicmp(tbuf, ubuf) == 0 ||
                            _wcsnicmp(tbuf, L"http://", 7) == 0 ||
                            _wcsnicmp(tbuf, L"https://", 8) == 0)
                            tbuf[0] = L'\0';
                    }
                }
            }
            if (tbuf[0])
                _snwprintf(ins, 2399, L"[%ls](%ls)\r\n", tbuf, ubuf);
            else
                _snwprintf(ins, 2399, L"[%ls]\r\n", ubuf);
            ins[2399] = L'\0';
            pad_insert_dropped_text(ins);
            return;
        }
    }
    if (text && text[0]) {
        size_t ti = 0, tl = wcslen(text);
        while (ti < tl && (text[ti] == L' ' || text[ti] == L'\t' || text[ti] == L'\r' || text[ti] == L'\n')) ti++;
        while (tl > ti && (text[tl - 1] == L' ' || text[tl - 1] == L'\t' || text[tl - 1] == L'\r' || text[tl - 1] == L'\n')) tl--;
        if (tl > ti) {
            int is_single_url = 0;
            if ((tl - ti > 7 && _wcsnicmp(text + ti, L"http://", 7) == 0) ||
                (tl - ti > 8 && _wcsnicmp(text + ti, L"https://", 8) == 0)) {
                size_t k;
                is_single_url = 1;
                for (k = ti; k < tl; k++) {
                    if (text[k] == L' ' || text[k] == L'\t' || text[k] == L'\r' || text[k] == L'\n') {
                        is_single_url = 0;
                        break;
                    }
                }
            }
            if (is_single_url && tl - ti < 2048) {
                wchar_t ins[2064];
                ins[0] = L'[';
                memcpy(ins + 1, text + ti, (tl - ti) * sizeof(wchar_t));
                ins[1 + (tl - ti)] = L']';
                ins[2 + (tl - ti)] = L'\r';
                ins[3 + (tl - ti)] = L'\n';
                ins[4 + (tl - ti)] = L'\0';
                pad_insert_dropped_text(ins);
            } else {
                wchar_t *ins = (wchar_t *)malloc((tl - ti + 4) * sizeof(wchar_t));
                if (ins) {
                    memcpy(ins, text + ti, (tl - ti) * sizeof(wchar_t));
                    ins[tl - ti] = L'\r';
                    ins[tl - ti + 1] = L'\n';
                    ins[tl - ti + 2] = L'\0';
                    pad_insert_dropped_text(ins);
                    free(ins);
                }
            }
        }
    }
}

typedef struct PadDropTarget {
    IDropTarget iface;
    LONG ref_cnt;
    CLIPFORMAT cf_url_w;
    CLIPFORMAT cf_url_a;
} PadDropTarget;

static int pad_dt_can_accept(PadDropTarget *dt, IDataObject *pDataObj)
{
    FORMATETC fe;
    if (!pDataObj) return 0;
    fe.ptd = NULL;
    fe.dwAspect = DVASPECT_CONTENT;
    fe.lindex = -1;
    fe.tymed = TYMED_HGLOBAL;

    fe.cfFormat = CF_HDROP;
    if (pDataObj->lpVtbl->QueryGetData(pDataObj, &fe) == S_OK) return 1;
    if (dt->cf_url_w) {
        fe.cfFormat = dt->cf_url_w;
        if (pDataObj->lpVtbl->QueryGetData(pDataObj, &fe) == S_OK) return 1;
    }
    if (dt->cf_url_a) {
        fe.cfFormat = dt->cf_url_a;
        if (pDataObj->lpVtbl->QueryGetData(pDataObj, &fe) == S_OK) return 1;
    }
    fe.cfFormat = CF_UNICODETEXT;
    if (pDataObj->lpVtbl->QueryGetData(pDataObj, &fe) == S_OK) return 1;
    return 0;
}

static HRESULT STDMETHODCALLTYPE pad_dt_QueryInterface(IDropTarget *This, REFIID riid, void **ppv)
{
    if (!ppv) return E_POINTER;
    if (IsEqualIID(riid, &IID_IUnknown) || IsEqualIID(riid, &IID_IDropTarget)) {
        *ppv = This;
        This->lpVtbl->AddRef(This);
        return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE pad_dt_AddRef(IDropTarget *This)
{
    PadDropTarget *dt = (PadDropTarget *)This;
    return (ULONG)InterlockedIncrement(&dt->ref_cnt);
}

static ULONG STDMETHODCALLTYPE pad_dt_Release(IDropTarget *This)
{
    PadDropTarget *dt = (PadDropTarget *)This;
    LONG r = InterlockedDecrement(&dt->ref_cnt);
    if (r == 0) free(dt);
    return (ULONG)r;
}

static HRESULT STDMETHODCALLTYPE pad_dt_DragEnter(IDropTarget *This, IDataObject *pDataObj,
                                                  DWORD grfKeyState, POINTL pt, DWORD *pdwEffect)
{
    PadDropTarget *dt = (PadDropTarget *)This;
    (void)grfKeyState; (void)pt;
    if (pdwEffect) {
        if (pad_dt_can_accept(dt, pDataObj))
            *pdwEffect = (*pdwEffect & DROPEFFECT_COPY) ? DROPEFFECT_COPY
                       : ((*pdwEffect & DROPEFFECT_LINK) ? DROPEFFECT_LINK : DROPEFFECT_COPY);
        else
            *pdwEffect = DROPEFFECT_NONE;
    }
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE pad_dt_DragOver(IDropTarget *This, DWORD grfKeyState,
                                                 POINTL pt, DWORD *pdwEffect)
{
    (void)This; (void)grfKeyState; (void)pt;
    if (pdwEffect)
        *pdwEffect = (*pdwEffect & DROPEFFECT_COPY) ? DROPEFFECT_COPY
                   : ((*pdwEffect & DROPEFFECT_LINK) ? DROPEFFECT_LINK : DROPEFFECT_COPY);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE pad_dt_DragLeave(IDropTarget *This)
{
    (void)This;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE pad_dt_Drop(IDropTarget *This, IDataObject *pDataObj,
                                             DWORD grfKeyState, POINTL pt, DWORD *pdwEffect)
{
    PadDropTarget *dt = (PadDropTarget *)This;
    FORMATETC fe;
    STGMEDIUM stg;
    (void)grfKeyState; (void)pt;
    if (!pDataObj) {
        if (pdwEffect) *pdwEffect = DROPEFFECT_NONE;
        return S_OK;
    }

    fe.ptd = NULL;
    fe.dwAspect = DVASPECT_CONTENT;
    fe.lindex = -1;
    fe.tymed = TYMED_HGLOBAL;

    /* 1. Local files / images / .url shortcuts */
    fe.cfFormat = CF_HDROP;
    memset(&stg, 0, sizeof(stg));
    if (SUCCEEDED(pDataObj->lpVtbl->GetData(pDataObj, &fe, &stg))) {
        pad_handle_hdrop((HDROP)stg.hGlobal);
        ReleaseStgMedium(&stg);
        if (pdwEffect) *pdwEffect = DROPEFFECT_COPY;
        return S_OK;
    }

    /* 2. Browser URL (UniformResourceLocatorW / A) + optional text title */
    {
        wchar_t *url_w = NULL;
        wchar_t *txt_w = NULL;

        if (dt->cf_url_w) {
            fe.cfFormat = dt->cf_url_w;
            memset(&stg, 0, sizeof(stg));
            if (SUCCEEDED(pDataObj->lpVtbl->GetData(pDataObj, &fe, &stg))) {
                const wchar_t *p = (const wchar_t *)GlobalLock(stg.hGlobal);
                if (p) {
                    url_w = _wcsdup(p);
                    GlobalUnlock(stg.hGlobal);
                }
                ReleaseStgMedium(&stg);
            }
        }
        if (!url_w && dt->cf_url_a) {
            fe.cfFormat = dt->cf_url_a;
            memset(&stg, 0, sizeof(stg));
            if (SUCCEEDED(pDataObj->lpVtbl->GetData(pDataObj, &fe, &stg))) {
                const char *p = (const char *)GlobalLock(stg.hGlobal);
                if (p) {
                    int n = MultiByteToWideChar(CP_ACP, 0, p, -1, NULL, 0);
                    if (n > 0) {
                        url_w = (wchar_t *)malloc((size_t)n * sizeof(wchar_t));
                        if (url_w) MultiByteToWideChar(CP_ACP, 0, p, -1, url_w, n);
                    }
                    GlobalUnlock(stg.hGlobal);
                }
                ReleaseStgMedium(&stg);
            }
        }

        fe.cfFormat = CF_UNICODETEXT;
        memset(&stg, 0, sizeof(stg));
        if (SUCCEEDED(pDataObj->lpVtbl->GetData(pDataObj, &fe, &stg))) {
            const wchar_t *p = (const wchar_t *)GlobalLock(stg.hGlobal);
            if (p) {
                txt_w = _wcsdup(p);
                GlobalUnlock(stg.hGlobal);
            }
            ReleaseStgMedium(&stg);
        }

        if (url_w || txt_w) {
            pad_handle_dropped_url_or_text(url_w, txt_w);
            free(url_w);
            free(txt_w);
            if (pdwEffect) *pdwEffect = DROPEFFECT_COPY;
            return S_OK;
        }
    }

    if (pdwEffect) *pdwEffect = DROPEFFECT_NONE;
    return S_OK;
}

static IDropTargetVtbl g_pad_dt_vtbl = {
    pad_dt_QueryInterface,
    pad_dt_AddRef,
    pad_dt_Release,
    pad_dt_DragEnter,
    pad_dt_DragOver,
    pad_dt_DragLeave,
    pad_dt_Drop
};

static int pad_register_drop_target(HWND hwnd)
{
    PadDropTarget *dt;
    HRESULT hr;
    if (!hwnd || !IsWindow(hwnd)) return 0;
    dt = (PadDropTarget *)calloc(1, sizeof(PadDropTarget));
    if (!dt) return 0;
    dt->iface.lpVtbl = &g_pad_dt_vtbl;
    dt->ref_cnt = 1;
    dt->cf_url_w = (CLIPFORMAT)RegisterClipboardFormatW(L"UniformResourceLocatorW");
    dt->cf_url_a = (CLIPFORMAT)RegisterClipboardFormatW(L"UniformResourceLocator");
    hr = RegisterDragDrop(hwnd, &dt->iface);
    dt->iface.lpVtbl->Release(&dt->iface);
    return SUCCEEDED(hr) ? 1 : 0;
}

static LRESULT CALLBACK pad_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SIZE:
        pad_layout(hwnd);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_EXITSIZEMOVE: {
        RECT wr;
        if (GetWindowRect(hwnd, &wr)) {
            g_app.pad_x = wr.left;
            g_app.pad_y = wr.top;
            g_app.pad_w = wr.right - wr.left;
            g_app.pad_h = wr.bottom - wr.top;
            save_ini();
        }
        return 0;
    }
    case WM_NCHITTEST: {
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        RECT wr;
        int lx, ly, w, h;
        int hdr_h = g_app.pad_minimal ? 26 : 42;
        const int b = 6;
        GetWindowRect(hwnd, &wr);
        lx = pt.x - wr.left;
        ly = pt.y - wr.top;
        w = wr.right - wr.left;
        h = wr.bottom - wr.top;

        if (lx >= w - 12 && ly >= h - 12) return HTBOTTOMRIGHT;
        if (lx < b && ly < b)             return HTTOPLEFT;
        if (lx >= w - b && ly < b)        return HTTOPRIGHT;
        if (lx < b && ly >= h - b)        return HTBOTTOMLEFT;
        if (lx < b)                       return HTLEFT;
        if (lx >= w - 4)                  return HTRIGHT;
        if (ly < b)                       return HTTOP;
        if (ly >= h - b)                  return HTBOTTOM;
        /* Keep top-center pushpin clickable as client area */
        if (ly < 22 && lx >= w / 2 - 12 && lx <= w / 2 + 12)
            return HTCLIENT;
        if (ly < hdr_h)                   return HTCAPTION;
        return HTCLIENT;
    }
    case WM_LBUTTONDOWN: {
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        POINT pt = { x, y };
        if (!g_app.pad_edit_mode && !IsRectEmpty(&g_app.pad_sb_rc) && PtInRect(&g_app.pad_sb_rc, pt)) {
            int track_h = g_app.pad_sb_rc.bottom - g_app.pad_sb_rc.top;
            int thumb_h = g_app.pad_sb_thumb_rc.bottom - g_app.pad_sb_thumb_rc.top;
            int view_h = track_h;
            int max_s = g_app.pad_content_h - view_h;
            if (max_s < 1) max_s = 1;
            if (!PtInRect(&g_app.pad_sb_thumb_rc, pt) && track_h > thumb_h) {
                int rel = y - g_app.pad_sb_rc.top - thumb_h / 2;
                if (rel < 0) rel = 0;
                if (rel > track_h - thumb_h) rel = track_h - thumb_h;
                g_app.pad_scroll = (int)((int64_t)rel * max_s / (track_h - thumb_h));
                pad_update_title_tooltip(hwnd);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            g_app.pad_sb_drag = 1;
            g_app.pad_sb_drag_y0 = y;
            g_app.pad_sb_scroll0 = g_app.pad_scroll;
            SetCapture(hwnd);
            return 0;
        }
        break;
    }
    case WM_MOUSEMOVE:
        if (g_app.pad_sb_drag && (wParam & MK_LBUTTON)) {
            int y = (short)HIWORD(lParam);
            int track_h = g_app.pad_sb_rc.bottom - g_app.pad_sb_rc.top;
            int thumb_h = g_app.pad_sb_thumb_rc.bottom - g_app.pad_sb_thumb_rc.top;
            int max_s = g_app.pad_content_h - track_h;
            if (max_s > 0 && track_h > thumb_h) {
                int dy = y - g_app.pad_sb_drag_y0;
                int ns = g_app.pad_sb_scroll0 + (int)((int64_t)dy * max_s / (track_h - thumb_h));
                if (ns < 0) ns = 0;
                if (ns > max_s) ns = max_s;
                if (ns != g_app.pad_scroll) {
                    g_app.pad_scroll = ns;
                    pad_update_title_tooltip(hwnd);
                    InvalidateRect(hwnd, NULL, FALSE);
                }
            }
            return 0;
        }
        break;
    case WM_CAPTURECHANGED:
        g_app.pad_sb_drag = 0;
        return 0;
    case WM_LBUTTONUP: {
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        RECT rc;
        if (g_app.pad_sb_drag) {
            g_app.pad_sb_drag = 0;
            if (GetCapture() == hwnd) ReleaseCapture();
            return 0;
        }
        GetClientRect(hwnd, &rc);
        if (y < 22 && x >= (rc.right / 2) - 12 && x <= (rc.right / 2) + 12) {
            SendMessageW(hwnd, WM_COMMAND, IDC_PAD_TOP, 0);
            return 0;
        }
        if (!IsRectEmpty(&g_app.pad_howm_rc) && PtInRect(&g_app.pad_howm_rc, (POINT){ x, y })) {
            POINT pt = { x, y };
            if (PtInRect(&g_app.pad_howm_all_rc, pt)) {
                show_howm_window();
                return 0;
            }
            if (y >= g_app.pad_howm_rc.top + 22) {
                int row = (y - (g_app.pad_howm_rc.top + 22) + g_app.pad_howm_scroll) / 20;
                if (row >= 0 && row < g_app.pad_howm_cnt) {
                    int target_pidx = g_app.pad_howm_items[row].page_idx;
                    int k, found = -1;
                    for (k = 0; k < g_app.pad_order_cnt; k++) {
                        if (g_app.pad_order[k] == target_pidx) { found = k; break; }
                    }
                    if (found < 0 && g_app.pad_query[0]) {
                        g_app.pad_query[0] = L'\0';
                        if (g_app.h_pad_srch_edit) SetWindowTextW(g_app.h_pad_srch_edit, L"");
                        pad_refresh_order();
                        for (k = 0; k < g_app.pad_order_cnt; k++) {
                            if (g_app.pad_order[k] == target_pidx) { found = k; break; }
                        }
                    }
                    if (found >= 0) {
                        g_app.pad_is_new = 0;
                        g_app.pad_pos = found;
                        pad_load_current();
                    }
                }
            }
            return 0;
        }
        if (!g_app.pad_edit_mode) {
            int hi = cs_hit_test(&g_app.pad_hits, x, y);
            if (hi >= 0) {
                const CsHitItem *it = &g_app.pad_hits.items[hi];
                if (it->kind == 1 && it->target[0]) {
                    int idx = cs_store_find(&g_app.store, it->target);
                    if (idx >= 0) {
                        int k;
                        for (k = 0; k < g_app.pad_order_cnt; k++) {
                            if (g_app.pad_order[k] == idx) {
                                g_app.pad_is_new = 0;
                                g_app.pad_pos = k;
                                pad_load_current();
                                return 0;
                            }
                        }
                    }
                } else if (it->kind == 2 && it->target[0]) {
                    ShellExecuteW(hwnd, L"open", it->target, NULL, NULL, SW_SHOWNORMAL);
                    return 0;
                } else if (it->kind == 3 && it->target[0]) {
                    ShellExecuteW(hwnd, L"open", it->target, NULL, NULL, SW_SHOWNORMAL);
                    return 0;
                }
            }
        }
        break;
    }
    case WM_LBUTTONDBLCLK: {
        int y = (short)HIWORD(lParam);
        int hdr_h = g_app.pad_minimal ? 26 : 42;
        if (y >= hdr_h && !g_app.pad_edit_mode &&
            (IsRectEmpty(&g_app.pad_howm_rc) || y < g_app.pad_howm_rc.top)) {
            g_app.pad_edit_mode = 1;
            pad_layout(hwnd);
            SetFocus(g_app.h_pad_edit);
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }
        break;
    }
    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        ScreenToClient(hwnd, &pt);
        if (!IsRectEmpty(&g_app.pad_howm_rc) && PtInRect(&g_app.pad_howm_rc, pt)) {
            int list_h = (g_app.pad_howm_rc.bottom - g_app.pad_howm_rc.top) - 22;
            int content_h = g_app.pad_howm_cnt * 20;
            int max_s = content_h - list_h;
            if (max_s < 0) max_s = 0;
            g_app.pad_howm_scroll -= (delta / 120) * 20;
            if (g_app.pad_howm_scroll < 0) g_app.pad_howm_scroll = 0;
            if (g_app.pad_howm_scroll > max_s) g_app.pad_howm_scroll = max_s;
            InvalidateRect(hwnd, &g_app.pad_howm_rc, FALSE);
            return 0;
        }
        if (!g_app.pad_edit_mode) {
            RECT rc;
            int hdr_h = g_app.pad_minimal ? 26 : 42;
            int srch_h = (!g_app.pad_minimal && g_app.pad_srch_open) ? 26 : 0;
            int body_bot;
            int view_h, max_s;
            GetClientRect(hwnd, &rc);
            body_bot = IsRectEmpty(&g_app.pad_howm_rc) ? (rc.bottom - 10) : (g_app.pad_howm_rc.top - 3);
            view_h = body_bot - (hdr_h + srch_h + 2);
            if (view_h < 40) view_h = 40;
            max_s = g_app.pad_content_h - view_h;
            if (max_s < 0) max_s = 0;
            g_app.pad_scroll -= (delta / 120) * 48;
            if (g_app.pad_scroll < 0) g_app.pad_scroll = 0;
            if (g_app.pad_scroll > max_s) g_app.pad_scroll = max_s;
            pad_update_title_tooltip(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        break;
    }
    case WM_KEYDOWN:
        if (!g_app.pad_edit_mode) {
            if (wParam == VK_LEFT)  { SendMessageW(hwnd, WM_COMMAND, IDC_PAD_PREV, 0); return 0; }
            if (wParam == VK_RIGHT) { SendMessageW(hwnd, WM_COMMAND, IDC_PAD_NEXT, 0); return 0; }
            if (wParam == VK_RETURN || wParam == 'E') {
                g_app.pad_edit_mode = 1;
                pad_layout(hwnd);
                SetFocus(g_app.h_pad_edit);
                InvalidateRect(hwnd, NULL, TRUE);
                return 0;
            }
            if (wParam == 'D' && (GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000)) {
                pad_insert_howm_kind(L'+');
                return 0;
            }
            if (wParam == 'T' && (GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000)) {
                show_howm_window();
                return 0;
            }
            if (wParam == 'F' && (GetKeyState(VK_CONTROL) & 0x8000)) {
                SendMessageW(hwnd, WM_COMMAND, IDC_PAD_SRCH_BTN, 0);
                return 0;
            }
            if (wParam == VK_ESCAPE) {
                if (g_app.pad_srch_open) {
                    SendMessageW(hwnd, WM_COMMAND, IDC_PAD_SRCH_BTN, 0);
                    return 0;
                }
                ShowWindow(hwnd, SW_HIDE);
                return 0;
            }
        }
        break;
    case WM_NCLBUTTONDBLCLK:
        if (wParam == HTCAPTION) {
            g_app.pad_minimal = !g_app.pad_minimal;
            pad_layout(hwnd);
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }
        break;
    case WM_NCRBUTTONUP:
    case WM_RBUTTONUP: {
        HMENU hm = CreatePopupMenu();
        HMENU hHowm = CreatePopupMenu();
        HMENU hProj = CreatePopupMenu();
        HMENU hCol = CreatePopupMenu();
        HMENU hAlp = CreatePopupMenu();
        HMENU hSort = CreatePopupMenu();
        POINT pt;
        int cmd, i;
        const wchar_t *cnames[6] = {
            TR(L"\u30AF\u30EA\u30FC\u30E0 (\u9EC4)", L"Warm Cream"),
            TR(L"\u30DF\u30F3\u30C8 (\u7DD1)", L"Mint Paper"),
            TR(L"\u30B9\u30AB\u30A4 (\u9752)", L"Sky Note"),
            TR(L"\u30B5\u30AF\u30E9 (\u6843)", L"Sakura"),
            TR(L"\u30C1\u30E3\u30B3\u30FC\u30EB (\u6697)", L"Charcoal Dark"),
            TR(L"\u30AF\u30E9\u30D5\u30C8 (\u8336)", L"Kraft Slate")
        };
        const wchar_t *anames[3] = {
            TR(L"\u4E0D\u900F\u660E (100%)", L"Opaque (100%)"),
            TR(L"\u5C11\u3057\u900F\u904E (93%)", L"Slightly Transparent (93%)"),
            TR(L"\u534A\u900F\u660E (82%)", L"Translucent (82%)")
        };
        const wchar_t *snames[6] = {
            TR(L"\u66F4\u65B0\u65E5\u9806 (\u76F4\u8FD1\u7DE8\u96C6)", L"Updated (Most Recent)"),
            TR(L"\u4F5C\u6210\u65E5\u9806", L"Created"),
            TR(L"\u30BF\u30A4\u30C8\u30EB\u9806", L"Title"),
            TR(L"\u30EA\u30F3\u30AF\u6570\u9806", L"Links"),
            TR(L"\u6700\u8FD1\u898B\u305F\u9806", L"Recently Viewed"),
            TR(L"\u4E88\u5B9A\u30FBTODO (howm) \u9806", L"Reminders (howm)")
        };
        for (i = 0; i < g_app.proj_cnt && i < 64; i++)
            AppendMenuW(hProj, MF_STRING | (g_app.cur_proj == i ? MF_CHECKED : 0), (UINT_PTR)(400 + i), g_app.projects[i].name);
        for (i = 0; i < 6; i++)
            AppendMenuW(hCol, MF_STRING | (g_app.pad_color == i ? MF_CHECKED : 0), (UINT_PTR)(200 + i), cnames[i]);
        for (i = 0; i < 3; i++)
            AppendMenuW(hAlp, MF_STRING | (g_app.pad_alpha == i ? MF_CHECKED : 0), (UINT_PTR)(210 + i), anames[i]);
        for (i = 0; i < 6; i++)
            AppendMenuW(hSort, MF_STRING | (g_app.pad_sort == i ? MF_CHECKED : 0), (UINT_PTR)(220 + i), snames[i]);

        AppendMenuW(hHowm, MF_STRING, 301, TR(L"[+ TODO]  \u6642\u9593\u3067\u3058\u308F\u3058\u308F\u6D6E\u4E0A (Ctrl+Shift+D)", L"[+ TODO]  Gradually rises (Ctrl+Shift+D)"));
        AppendMenuW(hHowm, MF_STRING, 302, TR(L"[! \u7DE0\u5207]  \u671F\u65E5\u304C\u8FD1\u3065\u304F\u3068\u6025\u6D6E\u4E0A", L"[! Deadline]  Rises sharply near due date"));
        AppendMenuW(hHowm, MF_STRING, 303, TR(L"[@ \u4E88\u5B9A]  \u5F53\u65E5\u306B\u5411\u3051\u3066\u6D6E\u4E0A", L"[@ Schedule]  Rises toward event day"));
        AppendMenuW(hHowm, MF_STRING, 304, TR(L"[- \u899A\u66F8]  \u6642\u9593\u3067\u81EA\u7136\u306B\u6C88\u3080", L"[- Note]  Sinks over time"));
        AppendMenuW(hHowm, MF_STRING, 305, TR(L"[~ \u4FDD\u7559]  \u305F\u307E\u306B\u6D6E\u304D\u6C88\u307F", L"[~ Defer]  Periodically surfaces"));
        AppendMenuW(hHowm, MF_STRING, 306, TR(L"[. \u5B8C\u4E86]  \u5B8C\u4E86\u6E08\u307F\u306B\u3059\u308B", L"[. Done]  Mark as done"));
        AppendMenuW(hHowm, MF_SEPARATOR, 0, NULL);
        AppendMenuW(hHowm, MF_STRING, 307, TR(L"\u4E88\u5B9A\u30FBTODO \u4E00\u89A7\u3092\u958B\u304F (Ctrl+Shift+T)", L"Open Schedule / TODO List (Ctrl+Shift+T)"));

        AppendMenuW(hm, MF_STRING, 10, g_app.pad_edit_mode
                    ? TR(L"\u4FDD\u5B58\u3057\u3066\u30EC\u30F3\u30C0\u30EA\u30F3\u30B0\u8868\u793A\u3078", L"Save & Switch to Rendered View")
                    : TR(L"\u7DE8\u96C6\u30E2\u30FC\u30C9\u3078\u5207\u66FF", L"Switch to Edit Mode"));
        AppendMenuW(hm, MF_STRING, 11, TR(L"\u65B0\u3057\u3044\u767D\u7D19\u306E\u4ED8\u7B8B", L"New Blank Sticky"));
        AppendMenuW(hm, MF_POPUP, (UINT_PTR)hHowm, TR(L"\u30EA\u30DE\u30A4\u30F3\u30C0\u633F\u5165 (howm)", L"Insert Reminder (howm)"));
        AppendMenuW(hm, MF_STRING, 12, TR(L"\u30E1\u30E2\u3092\u691C\u7D22 (Ctrl+F)", L"Search Notes (Ctrl+F)"));
        AppendMenuW(hm, MF_POPUP, (UINT_PTR)hProj, TR(L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u5207\u66FF", L"Switch Project"));
        AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuW(hm, MF_POPUP, (UINT_PTR)hCol,  TR(L"\u4ED8\u7B8B\u306E\u8272", L"Color"));
        AppendMenuW(hm, MF_POPUP, (UINT_PTR)hAlp,  TR(L"\u900F\u904E\u5EA6", L"Opacity"));
        AppendMenuW(hm, MF_POPUP, (UINT_PTR)hSort, TR(L"\u4E26\u3073\u9806", L"Sort Order"));
        AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuW(hm, MF_STRING | (g_app.pad_topmost ? MF_CHECKED : 0), 13,
                    TR(L"\u6700\u524D\u9762\u306B\u30D4\u30F3\u7559\u3081", L"Pin Always on Top"));
        AppendMenuW(hm, MF_STRING | (g_app.pad_minimal ? MF_CHECKED : 0), 14,
                    TR(L"\u8CBC\u308A\u4ED8\u3051\u8868\u793A (\u30DC\u30BF\u30F3\u975E\u8868\u793A)", L"Minimal Pinned View (Hide Buttons)"));
        AppendMenuW(hm, MF_STRING | (g_app.pad_howm_split ? MF_CHECKED : 0), 16,
                    TR(L"\u4E0B\u534A\u5206\u306B\u4E88\u5B9A\u30FBTODO(howm)\u3092\u5E38\u6642\u8868\u793A", L"Split Bottom: howm Reminders"));
        AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuW(hm, MF_STRING, 15, TR(L"\u7D19\u675F\u4ED8\u7B8B\u3092\u9589\u3058\u308B", L"Close Sticky Pad"));

        GetCursorPos(&pt);
        SetForegroundWindow(hwnd);
        cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
        PostMessageW(hwnd, WM_NULL, 0, 0);
        DestroyMenu(hm);

        if (cmd == 10) SendMessageW(hwnd, WM_COMMAND, IDC_PAD_MODE, 0);
        else if (cmd == 11) SendMessageW(hwnd, WM_COMMAND, IDC_PAD_NEW, 0);
        else if (cmd == 12) SendMessageW(hwnd, WM_COMMAND, IDC_PAD_SRCH_BTN, 0);
        else if (cmd == 13) SendMessageW(hwnd, WM_COMMAND, IDC_PAD_TOP, 0);
        else if (cmd == 14) { g_app.pad_minimal = !g_app.pad_minimal; pad_layout(hwnd); InvalidateRect(hwnd, NULL, TRUE); }
        else if (cmd == 16) {
            g_app.pad_howm_split = !g_app.pad_howm_split;
            g_app.pad_howm_scroll = 0;
            refresh_home_howm();
            save_ini();
            pad_layout(hwnd);
            InvalidateRect(hwnd, NULL, TRUE);
        }
        else if (cmd == 15) ShowWindow(hwnd, SW_HIDE);
        else if (cmd >= 200 && cmd < 206) { g_app.pad_color = cmd - 200; pad_apply_style(hwnd); save_ini(); }
        else if (cmd >= 210 && cmd < 213) { g_app.pad_alpha = cmd - 210; pad_apply_style(hwnd); save_ini(); }
        else if (cmd >= 220 && cmd < 226) {
            g_app.pad_sort = cmd - 220;
            g_app.pad_is_new = 0;
            g_app.pad_pos = 0;
            save_ini();
            pad_refresh_order();
            pad_load_current();
        } else if (cmd == 301) { pad_insert_howm_kind(L'+');
        } else if (cmd == 302) { pad_insert_howm_kind(L'!');
        } else if (cmd == 303) { pad_insert_howm_kind(L'@');
        } else if (cmd == 304) { pad_insert_howm_kind(L'-');
        } else if (cmd == 305) { pad_insert_howm_kind(L'~');
        } else if (cmd == 306) { pad_insert_howm_kind(L'.');
        } else if (cmd == 307) { show_howm_window();
        } else if (cmd >= 400 && cmd < 400 + g_app.proj_cnt) {
            switch_project(g_app.projects[cmd - 400].dir);
            g_app.pad_is_new = 0;
            g_app.pad_pos = 0;
            pad_refresh_order();
            if (g_app.pad_order_cnt > 0) pad_load_current();
            else { g_app.pad_is_new = 1; pad_load_current(); }
        }
        return 0;
    }
    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *dis = (const DRAWITEMSTRUCT *)lParam;
        if (dis && dis->CtlType == ODT_BUTTON) {
            const PadPalette *pal = pad_cur_palette();
            int pressed = (dis->itemState & ODS_SELECTED) ? 1 : 0;
            RECT rc = dis->rcItem;
            HDC hdc = dis->hDC;
            int cx = (rc.left + rc.right) / 2 + (pressed ? 1 : 0);
            int cy = (rc.top + rc.bottom) / 2 + (pressed ? 1 : 0);
            COLORREF fg = pal->text;
            HBRUSH br = CreateSolidBrush(pressed ? pal->fold : pal->header);
            HPEN pn, op;
            HBRUSH ib, ob;

            FillRect(hdc, &rc, br);
            DeleteObject(br);
            if (pressed) {
                pn = CreatePen(PS_SOLID, 1, pal->border);
                op = SelectObject(hdc, pn);
                ob = SelectObject(hdc, GetStockObject(NULL_BRUSH));
                RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 5, 5);
                SelectObject(hdc, op);
                SelectObject(hdc, ob);
                DeleteObject(pn);
            }

            if (dis->CtlID == IDC_PAD_MODE && g_app.pad_edit_mode)
                fg = pal->accent;
            else if (dis->CtlID == IDC_PAD_SRCH_BTN && (g_app.pad_srch_open || g_app.pad_query[0]))
                fg = pal->accent;
            else if (dis->CtlID == IDC_PAD_DROP)
                fg = pal->accent;

            pn = CreatePen(PS_SOLID, 1, fg);
            ib = CreateSolidBrush(fg);
            op = SelectObject(hdc, pn);
            ob = SelectObject(hdc, ib);

            switch (dis->CtlID) {
            case IDC_PAD_PREV: {
                POINT tri[3] = { { cx - 4, cy }, { cx + 3, cy - 4 }, { cx + 3, cy + 4 } };
                Polygon(hdc, tri, 3);
                break;
            }
            case IDC_PAD_NEXT: {
                POINT tri[3] = { { cx + 4, cy }, { cx - 3, cy - 4 }, { cx - 3, cy + 4 } };
                Polygon(hdc, tri, 3);
                break;
            }
            case IDC_PAD_NEW: {
                HPEN p2 = CreatePen(PS_SOLID, 2, fg);
                SelectObject(hdc, p2);
                MoveToEx(hdc, cx - 5, cy, NULL); LineTo(hdc, cx + 6, cy);
                MoveToEx(hdc, cx, cy - 5, NULL); LineTo(hdc, cx, cy + 6);
                SelectObject(hdc, pn);
                DeleteObject(p2);
                break;
            }
            case IDC_PAD_DROP: {
                /* Tray + downward arrow ("drop/save into project") */
                HPEN p2 = CreatePen(PS_SOLID, 2, fg);
                SelectObject(hdc, p2);
                MoveToEx(hdc, cx, cy - 6, NULL); LineTo(hdc, cx, cy + 2);
                MoveToEx(hdc, cx - 3, cy - 1, NULL); LineTo(hdc, cx, cy + 2);
                MoveToEx(hdc, cx + 3, cy - 1, NULL); LineTo(hdc, cx, cy + 2);
                MoveToEx(hdc, cx - 6, cy + 2, NULL); LineTo(hdc, cx - 6, cy + 5);
                LineTo(hdc, cx + 6, cy + 5); LineTo(hdc, cx + 6, cy + 2);
                SelectObject(hdc, pn);
                DeleteObject(p2);
                break;
            }
            case IDC_PAD_SRCH_BTN: {
                /* Magnifying glass icon */
                HPEN p2 = CreatePen(PS_SOLID, 2, fg);
                SelectObject(hdc, p2);
                SelectObject(hdc, GetStockObject(NULL_BRUSH));
                Ellipse(hdc, cx - 5, cy - 5, cx + 3, cy + 3);
                MoveToEx(hdc, cx + 2, cy + 2, NULL);
                LineTo(hdc, cx + 6, cy + 6);
                SelectObject(hdc, pn);
                SelectObject(hdc, ib);
                DeleteObject(p2);
                break;
            }
            case IDC_PAD_SORT: {
                /* Up/Down sort arrows */
                MoveToEx(hdc, cx - 3, cy + 4, NULL); LineTo(hdc, cx - 3, cy - 5);
                MoveToEx(hdc, cx - 6, cy - 2, NULL); LineTo(hdc, cx - 3, cy - 5);
                MoveToEx(hdc, cx,     cy - 2, NULL); LineTo(hdc, cx - 3, cy - 5);
                MoveToEx(hdc, cx + 3, cy - 4, NULL); LineTo(hdc, cx + 3, cy + 5);
                MoveToEx(hdc, cx,     cy + 2, NULL); LineTo(hdc, cx + 3, cy + 5);
                MoveToEx(hdc, cx + 6, cy + 2, NULL); LineTo(hdc, cx + 3, cy + 5);
                break;
            }
            case IDC_PAD_COL: {
                HBRUSH bc = CreateSolidBrush(pal->accent);
                SelectObject(hdc, bc);
                Ellipse(hdc, cx - 5, cy - 5, cx + 6, cy + 6);
                SelectObject(hdc, ib);
                DeleteObject(bc);
                break;
            }
            case IDC_PAD_ALP: {
                /* Half-filled opacity circle */
                SelectObject(hdc, GetStockObject(NULL_BRUSH));
                Ellipse(hdc, cx - 5, cy - 5, cx + 6, cy + 6);
                SelectObject(hdc, ib);
                Chord(hdc, cx - 5, cy - 5, cx + 6, cy + 6, cx, cy - 5, cx, cy + 6);
                break;
            }
            case IDC_PAD_MODE: {
                HPEN p2 = CreatePen(PS_SOLID, 2, fg);
                SelectObject(hdc, p2);
                if (g_app.pad_edit_mode) {
                    /* Checkmark icon: save & return to rendered view */
                    MoveToEx(hdc, cx - 5, cy, NULL);
                    LineTo(hdc, cx - 1, cy + 4);
                    LineTo(hdc, cx + 6, cy - 4);
                } else {
                    /* Pencil icon: enter edit mode */
                    MoveToEx(hdc, cx - 4, cy + 4, NULL);
                    LineTo(hdc, cx + 4, cy - 4);
                    MoveToEx(hdc, cx - 5, cy + 5, NULL);
                    LineTo(hdc, cx - 2, cy + 5);
                }
                SelectObject(hdc, pn);
                DeleteObject(p2);
                break;
            }
            case IDC_PAD_SRCH_CLR:
            case IDC_PAD_CLS: {
                HPEN p2 = CreatePen(PS_SOLID, 2, fg);
                SelectObject(hdc, p2);
                MoveToEx(hdc, cx - 4, cy - 4, NULL); LineTo(hdc, cx + 5, cy + 5);
                MoveToEx(hdc, cx + 4, cy - 4, NULL); LineTo(hdc, cx - 5, cy + 5);
                SelectObject(hdc, pn);
                DeleteObject(p2);
                break;
            }
            case IDC_PAD_SRCH_HIST: {
                POINT tri[3] = { { cx - 4, cy - 2 }, { cx + 4, cy - 2 }, { cx, cy + 3 } };
                Polygon(hdc, tri, 3);
                break;
            }
            }

            SelectObject(hdc, op);
            SelectObject(hdc, ob);
            DeleteObject(pn);
            DeleteObject(ib);
            return TRUE;
        }
        break;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc, r_acc, r_hdr, r_body;
        const PadPalette *pal = pad_cur_palette();
        HBRUSH br;
        HPEN pen, old_p;
        int cw, ch;
        int hdr_h = g_app.pad_minimal ? 26 : 42;

        GetClientRect(hwnd, &rc);
        cw = rc.right - rc.left;
        ch = rc.bottom - rc.top;

        /* Top accent tape strip (3px) */
        SetRect(&r_acc, 0, 0, cw, 3);
        br = CreateSolidBrush(pal->accent);
        FillRect(hdc, &r_acc, br);
        DeleteObject(br);

        /* Header bar */
        SetRect(&r_hdr, 0, 3, cw, hdr_h);
        br = CreateSolidBrush(pal->header);
        FillRect(hdc, &r_hdr, br);
        DeleteObject(br);

        /* Main paper body */
        SetRect(&r_body, 0, hdr_h, cw, ch - 8);
        br = CreateSolidBrush(pal->body);
        FillRect(hdc, &r_body, br);
        DeleteObject(br);

        /* Render note body with main HopNote rendering engine when in view mode */
        if (!g_app.pad_edit_mode) {
            const wchar_t *body = L"";
            CsRenderCtx pad_rc = g_app.rctx;
            int srch_h = (!g_app.pad_minimal && g_app.pad_srch_open) ? 26 : 0;
            int txt_bot = IsRectEmpty(&g_app.pad_howm_rc) ? (ch - 10) : (g_app.pad_howm_rc.top - 3);
            RECT r_txt = { 6, hdr_h + srch_h + 2, cw - 4, txt_bot };
            int view_h = r_txt.bottom - r_txt.top;
            int saved;

            if (!g_app.pad_is_new && g_app.pad_order &&
                g_app.pad_pos >= 0 && g_app.pad_pos < g_app.pad_order_cnt) {
                int pidx = g_app.pad_order[g_app.pad_pos];
                if (pidx >= 0 && pidx < g_app.store.count && g_app.store.pages[pidx].body)
                    body = g_app.store.pages[pidx].body;
            }

            pad_rc.th.is_dark     = (g_app.pad_color == 4) ? 1 : 0;
            pad_rc.dark_mode      = pad_rc.th.is_dark;
            pad_rc.th.bg          = pal->body;
            pad_rc.th.card_bg     = pal->body;
            pad_rc.th.panel_bg    = pal->header;
            pad_rc.th.text        = pal->text;
            pad_rc.th.text_dim    = pad_rc.th.is_dark ? RGB(156, 166, 184) : RGB(112, 104, 86);
            pad_rc.th.link        = pad_rc.th.is_dark ? RGB(118, 185, 255) : RGB(24, 98, 198);
            pad_rc.th.card_border = pal->border;
            pad_rc.th.border      = pal->border;
            pad_rc.th.code_bg     = pal->header;
            pad_rc.th.code_text   = pal->text;
            pad_rc.th.quote_bar   = pal->accent;
            pad_rc.th.grid_line   = 0;
            pad_rc.th.grid_step   = 0;
            /* Scale down heading/title fonts to fit compact sticky note width */
            pad_rc.f_title        = g_app.rctx.f_h2 ? g_app.rctx.f_h2 : g_app.rctx.f_bold;
            pad_rc.f_h1           = g_app.rctx.f_h2 ? g_app.rctx.f_h2 : g_app.rctx.f_bold;
            pad_rc.f_h2           = g_app.rctx.f_bold ? g_app.rctx.f_bold : g_app.rctx.f_body;

            cs_hit_clear(&g_app.pad_hits);
            saved = SaveDC(hdc);
            IntersectClipRect(hdc, r_txt.left, r_txt.top, r_txt.right, r_txt.bottom);
            g_app.pad_content_h = cs_render_preview(hdc, &pad_rc, &g_app.store,
                                                    body, &r_txt, g_app.pad_scroll, &g_app.pad_hits);
            RestoreDC(hdc, saved);

            /* Hit rect matching the scrollbar drawn by cs_render_preview (wider 16px grab zone) */
            SetRectEmpty(&g_app.pad_sb_rc);
            SetRectEmpty(&g_app.pad_sb_thumb_rc);
            if (view_h > 24 && g_app.pad_content_h > view_h) {
                int max_s = g_app.pad_content_h - view_h;
                int track_h = view_h - 8;
                int thumb_h = (int)((int64_t)track_h * view_h / g_app.pad_content_h);
                int thumb_y;
                if (thumb_h < 28) thumb_h = 28;
                if (thumb_h > track_h) thumb_h = track_h;
                if (g_app.pad_scroll > max_s) g_app.pad_scroll = max_s;
                thumb_y = r_txt.top + 4 + (max_s > 0 ? (int)((int64_t)g_app.pad_scroll * (track_h - thumb_h) / max_s) : 0);
                SetRect(&g_app.pad_sb_rc, r_txt.right - 16, r_txt.top + 4, r_txt.right, r_txt.bottom - 4);
                SetRect(&g_app.pad_sb_thumb_rc, r_txt.right - 16, thumb_y, r_txt.right, thumb_y + thumb_h);
            }
        }

        /* Bottom split pane: always-visible howm reminders */
        if (!IsRectEmpty(&g_app.pad_howm_rc)) {
            RECT hr = g_app.pad_howm_rc;
            RECT hbar = { 1, hr.top, cw - 1, hr.top + 20 };
            HBRUSH hbr = CreateSolidBrush(pal->header);
            HPEN hp = CreatePen(PS_SOLID, 1, pal->border);
            HGDIOBJ op = SelectObject(hdc, hp);
            int saved, ry, i;
            wchar_t hdr_txt[64];
            int is_dark = (g_app.pad_color == 4) ? 1 : 0;
            COLORREF link_c = is_dark ? RGB(118, 185, 255) : RGB(24, 98, 198);
            COLORREF dim_c  = is_dark ? RGB(156, 166, 184) : RGB(112, 104, 86);

            MoveToEx(hdc, 1, hr.top - 1, NULL);
            LineTo(hdc, cw - 1, hr.top - 1);
            FillRect(hdc, &hbar, hbr);
            DeleteObject(hbr);
            MoveToEx(hdc, 1, hbar.bottom, NULL);
            LineTo(hdc, cw - 1, hbar.bottom);
            SelectObject(hdc, op);
            DeleteObject(hp);

            SetBkMode(hdc, TRANSPARENT);
            SelectObject(hdc, g_app.rctx.f_bold ? g_app.rctx.f_bold : g_app.hfont_ui);
            SetTextColor(hdc, pal->text);
            _snwprintf(hdr_txt, 63, L"%ls (%d)", TR(L"\u4E88\u5B9A\u30FBTODO (howm)", L"howm Reminders"), g_app.pad_howm_cnt);
            hdr_txt[63] = L'\0';
            {
                RECT tr = { hr.left + 4, hr.top + 1, hr.right - 52, hr.top + 19 };
                DrawTextW(hdc, hdr_txt, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            }
            SelectObject(hdc, g_app.rctx.f_small ? g_app.rctx.f_small : g_app.hfont_ui);
            SetTextColor(hdc, link_c);
            SetRect(&g_app.pad_howm_all_rc, hr.right - 50, hr.top + 1, hr.right - 4, hr.top + 19);
            DrawTextW(hdc, TR(L"[\u4E00\u89A7]", L"[All]"), -1, &g_app.pad_howm_all_rc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            saved = SaveDC(hdc);
            IntersectClipRect(hdc, hr.left, hr.top + 22, hr.right, hr.bottom);
            if (g_app.pad_howm_cnt == 0) {
                RECT er = { hr.left + 6, hr.top + 26, hr.right - 6, hr.top + 46 };
                SelectObject(hdc, g_app.rctx.f_small ? g_app.rctx.f_small : g_app.hfont_ui);
                SetTextColor(hdc, dim_c);
                DrawTextW(hdc, TR(L"\u4E88\u5B9A\u30FBTODO \u306F\u3042\u308A\u307E\u305B\u3093", L"No active reminders"), -1, &er, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else {
                ry = hr.top + 22 - g_app.pad_howm_scroll;
                for (i = 0; i < g_app.pad_howm_cnt; i++) {
                    const CsReminder *it = &g_app.pad_howm_items[i];
                    if (ry + 20 >= hr.top + 22 && ry <= hr.bottom) {
                        COLORREF kc = is_dark ? RGB(92, 204, 138) : RGB(36, 136, 78);
                        wchar_t kch[4] = { L'[', it->kind, L']', L'\0' };
                        wchar_t dbuf[32];
                        RECT kr = { hr.left + 2, ry + 1, hr.left + 24, ry + 19 };
                        RECT dr = { hr.left + 25, ry + 1, hr.left + 94, ry + 19 };
                        RECT tr = { hr.left + 96, ry + 1, hr.right - 4, ry + 19 };
                        if (it->kind == L'!') kc = RGB(214, 58, 58);
                        else if (it->kind == L'@') kc = link_c;
                        else if (it->kind == L'-') kc = dim_c;
                        else if (it->kind == L'~') kc = RGB(180, 128, 32);

                        SelectObject(hdc, g_app.rctx.f_bold ? g_app.rctx.f_bold : g_app.hfont_ui);
                        SetTextColor(hdc, kc);
                        DrawTextW(hdc, kch, -1, &kr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                        if (it->days_diff == 0)
                            _snwprintf(dbuf, 31, L"%02d/%02d \u4ECA\u65E5", it->month, it->day);
                        else if (it->days_diff > 0)
                            _snwprintf(dbuf, 31, L"%02d/%02d +%d", it->month, it->day, it->days_diff);
                        else
                            _snwprintf(dbuf, 31, L"%02d/%02d -%d", it->month, it->day, -it->days_diff);
                        dbuf[31] = L'\0';
                        SelectObject(hdc, g_app.rctx.f_small ? g_app.rctx.f_small : g_app.hfont_ui);
                        SetTextColor(hdc, dim_c);
                        DrawTextW(hdc, dbuf, -1, &dr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                        SelectObject(hdc, g_app.hfont_ui);
                        SetTextColor(hdc, pal->text);
                        if (tr.right > tr.left + 12)
                            DrawTextW(hdc, it->text, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    }
                    ry += 20;
                }
            }
            RestoreDC(hdc, saved);
        }

        /* Bottom "paper stack" multi-layer edge */
        {
            RECT r1 = { 0, ch - 8, cw, ch - 4 };
            RECT r2 = { 0, ch - 4, cw, ch };
            HBRUSH b1 = CreateSolidBrush(pal->stack1);
            HBRUSH b2 = CreateSolidBrush(pal->stack2);
            FillRect(hdc, &r1, b1);
            FillRect(hdc, &r2, b2);
            DeleteObject(b1);
            DeleteObject(b2);
        }

        /* Header divider & outer subtle frame */
        pen = CreatePen(PS_SOLID, 1, pal->border);
        old_p = SelectObject(hdc, pen);
        if (!g_app.pad_minimal) {
            MoveToEx(hdc, 0, hdr_h, NULL); LineTo(hdc, cw, hdr_h);
        }
        MoveToEx(hdc, 0, ch - 8, NULL); LineTo(hdc, cw, ch - 8);
        MoveToEx(hdc, 0, ch - 4, NULL); LineTo(hdc, cw, ch - 4);
        {
            HGDIOBJ old_b = SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, 0, 0, cw, ch);
            SelectObject(hdc, old_b);
        }
        /* Dog-ear folded corner + resize grip at bottom-right */
        {
            POINT tri[3] = { { cw - 15, ch - 8 }, { cw - 1, ch - 8 }, { cw - 1, ch - 22 } };
            HBRUSH bfold = CreateSolidBrush(pal->fold);
            HGDIOBJ old_b = SelectObject(hdc, bfold);
            Polygon(hdc, tri, 3);
            SelectObject(hdc, old_b);
            DeleteObject(bfold);
        }
        SelectObject(hdc, old_p);
        DeleteObject(pen);

        /* Desktop pushpin at top-center */
        pad_draw_pushpin(hdc, cw / 2, 10, g_app.pad_topmost);

        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLOREDIT:
        if ((HWND)lParam == g_app.h_pad_edit) {
            HDC hdc = (HDC)wParam;
            const PadPalette *pal = pad_cur_palette();
            SetTextColor(hdc, pal->text);
            SetBkColor(hdc, pal->body);
            return (LRESULT)(g_app.hbr_pad_body ? g_app.hbr_pad_body : g_app.hbr_pad_bg);
        }
        break;
    case WM_CTLCOLORSTATIC:
        if ((HWND)lParam == g_app.h_pad_stat) {
            HDC hdc = (HDC)wParam;
            const PadPalette *pal = pad_cur_palette();
            SetTextColor(hdc, pal->text);
            SetBkColor(hdc, pal->header);
            return (LRESULT)(g_app.hbr_pad_hdr ? g_app.hbr_pad_hdr : g_app.hbr_bar_bg);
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
        case IDC_PAD_COL:
            g_app.pad_color = (g_app.pad_color + 1) % 6;
            pad_apply_style(hwnd);
            save_ini();
            return 0;
        case IDC_PAD_ALP:
            g_app.pad_alpha = (g_app.pad_alpha + 1) % 3;
            pad_apply_style(hwnd);
            save_ini();
            return 0;
        case IDC_PAD_STAT:
            if (HIWORD(wParam) == STN_CLICKED && g_app.proj_cnt > 0) {
                HMENU hm = CreatePopupMenu();
                RECT br;
                int cmd, pi;
                for (pi = 0; pi < g_app.proj_cnt && pi < 64; pi++) {
                    AppendMenuW(hm, MF_STRING | (g_app.cur_proj == pi ? MF_CHECKED : 0),
                                (UINT_PTR)(400 + pi), g_app.projects[pi].name);
                }
                GetWindowRect(g_app.h_pad_stat, &br);
                cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, br.left, br.bottom, 0, hwnd, NULL);
                DestroyMenu(hm);
                if (cmd >= 400 && cmd < 400 + g_app.proj_cnt) {
                    switch_project(g_app.projects[cmd - 400].dir);
                    g_app.pad_is_new = 0;
                    g_app.pad_pos = 0;
                    pad_refresh_order();
                    if (g_app.pad_order_cnt > 0) pad_load_current();
                    else { g_app.pad_is_new = 1; pad_load_current(); }
                }
            }
            return 0;
        case IDC_PAD_SRCH_EDIT:
            if (HIWORD(wParam) == EN_CHANGE && g_app.h_pad_srch_edit) {
                GetWindowTextW(g_app.h_pad_srch_edit, g_app.pad_query, 255);
                g_app.pad_query[255] = L'\0';
                g_app.pad_is_new = 0;
                g_app.pad_pos = 0;
                pad_refresh_order();
                if (g_app.pad_order_cnt > 0) {
                    pad_load_current();
                } else {
                    g_app.pad_edit_mode = 0;
                    pad_update_stat();
                    pad_layout(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            }
            return 0;
        case IDC_PAD_SRCH_CLR:
            if (g_app.pad_query[0]) {
                g_app.pad_query[0] = L'\0';
                if (g_app.h_pad_srch_edit) SetWindowTextW(g_app.h_pad_srch_edit, L"");
                g_app.pad_pos = 0;
                pad_refresh_order();
                if (g_app.pad_order_cnt > 0) pad_load_current();
                if (g_app.h_pad_srch_edit) SetFocus(g_app.h_pad_srch_edit);
            } else {
                g_app.pad_srch_open = 0;
                pad_layout(hwnd);
                InvalidateRect(hwnd, NULL, TRUE);
            }
            return 0;
        case IDC_PAD_SRCH_HIST: {
            HMENU hm = CreatePopupMenu();
            RECT br;
            int cmd, hi_i;
            if (g_app.pad_query[0])
                filter_hist_add(g_app.pad_query);
            if (g_app.filter_hist_cnt <= 0) {
                AppendMenuW(hm, MF_STRING | MF_GRAYED, 0,
                            TR(L"(\u691C\u7D22\u5C65\u6B74\u306F\u3042\u308A\u307E\u305B\u3093)", L"(No search history)"));
            } else {
                for (hi_i = 0; hi_i < g_app.filter_hist_cnt; hi_i++)
                    AppendMenuW(hm, MF_STRING, (UINT_PTR)(300 + hi_i), g_app.filter_hist[hi_i]);
                AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
                AppendMenuW(hm, MF_STRING, 399, TR(L"\u5C65\u6B74\u3092\u3059\u3079\u3066\u524A\u9664", L"Clear History"));
            }
            GetWindowRect(g_app.h_pad_srch_hist, &br);
            cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, br.left, br.bottom, 0, hwnd, NULL);
            DestroyMenu(hm);
            if (cmd >= 300 && cmd < 300 + g_app.filter_hist_cnt) {
                wcsncpy(g_app.pad_query, g_app.filter_hist[cmd - 300], 255);
                g_app.pad_query[255] = L'\0';
                if (g_app.h_pad_srch_edit) SetWindowTextW(g_app.h_pad_srch_edit, g_app.pad_query);
                g_app.pad_is_new = 0;
                g_app.pad_pos = 0;
                pad_refresh_order();
                if (g_app.pad_order_cnt > 0) pad_load_current();
            } else if (cmd == 399) {
                g_app.filter_hist_cnt = 0;
                save_ini();
            }
            return 0;
        }
        case IDC_PAD_SRCH_BTN:
            g_app.pad_srch_open = !g_app.pad_srch_open;
            if (!g_app.pad_srch_open && g_app.pad_query[0]) {
                g_app.pad_query[0] = L'\0';
                if (g_app.h_pad_srch_edit) SetWindowTextW(g_app.h_pad_srch_edit, L"");
                g_app.pad_pos = 0;
                pad_refresh_order();
                if (g_app.pad_order_cnt > 0) pad_load_current();
            }
            pad_layout(hwnd);
            InvalidateRect(hwnd, NULL, TRUE);
            if (g_app.pad_srch_open && g_app.h_pad_srch_edit)
                SetFocus(g_app.h_pad_srch_edit);
            return 0;
        case IDC_PAD_SORT: {
            HMENU hm = CreatePopupMenu();
            RECT br;
            int cmd;
            const wchar_t *snames[6] = {
                TR(L"\u66F4\u65B0\u65E5\u9806 (\u76F4\u8FD1\u7DE8\u96C6)", L"Updated (Most Recent)"),
                TR(L"\u4F5C\u6210\u65E5\u9806", L"Created"),
                TR(L"\u30BF\u30A4\u30C8\u30EB\u9806", L"Title"),
                TR(L"\u30EA\u30F3\u30AF\u6570\u9806", L"Links"),
                TR(L"\u6700\u8FD1\u898B\u305F\u9806", L"Recently Viewed"),
                TR(L"\u4E88\u5B9A\u30FBTODO (howm) \u9806", L"Reminders (howm)")
            };
            int si;
            for (si = 0; si < 6; si++) {
                AppendMenuW(hm, MF_STRING | (g_app.pad_sort == si ? MF_CHECKED : 0),
                            (UINT_PTR)(100 + si), snames[si]);
            }
            GetWindowRect(g_app.h_pad_sort, &br);
            cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, br.left, br.bottom, 0, hwnd, NULL);
            DestroyMenu(hm);
            if (cmd >= 100 && cmd < 106) {
                g_app.pad_sort = cmd - 100;
                g_app.pad_is_new = 0;
                g_app.pad_pos = 0;
                save_ini();
                pad_refresh_order();
                pad_load_current();
            }
            return 0;
        }
        case IDC_PAD_MODE:
            if (g_app.pad_edit_mode) {
                if (g_app.pad_is_new) {
                    if (GetWindowTextLengthW(g_app.h_pad_edit) > 0)
                        pad_save_and_drop(0);
                    else
                        return 0;
                } else {
                    pad_save_and_drop(0);
                }
                g_app.pad_edit_mode = 0;
                pad_layout(hwnd);
                InvalidateRect(hwnd, NULL, TRUE);
                SetFocus(hwnd);
            } else {
                g_app.pad_edit_mode = 1;
                pad_layout(hwnd);
                InvalidateRect(hwnd, NULL, TRUE);
                SetFocus(g_app.h_pad_edit);
            }
            if (g_app.h_pad_top) InvalidateRect(g_app.h_pad_top, NULL, FALSE);
            return 0;
        case IDC_PAD_TOP:
            g_app.pad_topmost = !g_app.pad_topmost;
            SetWindowPos(hwnd, g_app.pad_topmost ? HWND_TOPMOST : HWND_NOTOPMOST,
                         0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            InvalidateRect(hwnd, NULL, FALSE);
            save_ini();
            return 0;
        case IDC_PAD_CLS:
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        break;
    case WM_DROPFILES: {
        HDROP hd = (HDROP)wParam;
        pad_handle_hdrop(hd);
        DragFinish(hd);
        return 0;
    }
    case WM_DESTROY:
        if (g_app.h_pad_edit && IsWindow(g_app.h_pad_edit))
            RevokeDragDrop(g_app.h_pad_edit);
        RevokeDragDrop(hwnd);
        return 0;
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void add_toolbar_tooltip(HWND hTT, HWND hOwner, HWND hCtrl, const wchar_t *text);
static void filter_hist_add(const wchar_t *raw_q);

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
        wc.style = CS_DROPSHADOW | CS_DBLCLKS;
        wc.lpfnWndProc = pad_wnd_proc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = NULL;
        wc.lpszClassName = L"HopNotePadClass";
        RegisterClassExW(&wc);
        cls_reg = 1;
    }

    if (!g_app.h_pad_wnd || !IsWindow(g_app.h_pad_wnd)) {
        int wx = (g_app.pad_x > -90000) ? g_app.pad_x : (GetSystemMetrics(SM_CXSCREEN) - 380);
        int wy = (g_app.pad_y > -90000) ? g_app.pad_y : 80;
        int ww = g_app.pad_w >= 220 ? g_app.pad_w : 340;
        int wh = g_app.pad_h >= 180 ? g_app.pad_h : 380;
        if (wx < 0) wx = 40;
        if (wy < 0) wy = 40;
        g_app.h_pad_wnd = CreateWindowExW(
            WS_EX_TOOLWINDOW | WS_EX_LAYERED | (g_app.pad_topmost ? WS_EX_TOPMOST : 0),
            L"HopNotePadClass",
            L"HopNote \u7D19\u675F\u4ED8\u7B8B",
            WS_POPUP | WS_CLIPCHILDREN,
            wx, wy, ww, wh, NULL, NULL, hi, NULL);
        if (!g_app.h_pad_wnd) return;

        g_app.h_pad_prev = CreateWindowW(L"BUTTON", L"\u25C0", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_PREV, hi, NULL);
        g_app.h_pad_next = CreateWindowW(L"BUTTON", L"\u25B6", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_NEXT, hi, NULL);
        g_app.h_pad_new  = CreateWindowW(L"BUTTON", L"+",      WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_NEW, hi, NULL);
        g_app.h_pad_drop = CreateWindowW(L"BUTTON", L"\u653E\u308A\u8FBC\u3080", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_DROP, hi, NULL);
        g_app.h_pad_srch_btn = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_SRCH_BTN, hi, NULL);
        g_app.h_pad_sort     = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_SORT, hi, NULL);
        g_app.h_pad_srch_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_SRCH_EDIT, hi, NULL);
        g_app.h_pad_srch_clr  = CreateWindowW(L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_SRCH_CLR, hi, NULL);
        g_app.h_pad_srch_hist = CreateWindowW(L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_SRCH_HIST, hi, NULL);
        g_app.h_pad_col  = CreateWindowW(L"BUTTON", L"\u25CF", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_COL, hi, NULL);
        g_app.h_pad_alp  = CreateWindowW(L"BUTTON", L"\u25D0", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_ALP, hi, NULL);
        g_app.h_pad_top  = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_MODE, hi, NULL);
        g_app.h_pad_cls  = CreateWindowW(L"BUTTON", L"\u00D7", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_CLS, hi, NULL);
        g_app.h_pad_stat = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_NOTIFY | SS_ENDELLIPSIS, 0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_STAT, hi, NULL);
        g_app.h_pad_edit = CreateWindowExW(0, L"EDIT", L"",
                                           WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                                           0, 0, 0, 0, g_app.h_pad_wnd, (HMENU)IDC_PAD_EDIT, hi, NULL);
        SendMessageW(g_app.h_pad_prev, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_next, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_new,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_drop, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_srch_btn, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_sort, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_srch_edit, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_srch_clr,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_srch_hist, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_col,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_alp,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_top,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_cls,  WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_stat, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        SendMessageW(g_app.h_pad_edit, WM_SETFONT, (WPARAM)g_app.hfont_edit, TRUE);
        SendMessageW(g_app.h_pad_edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(8, 8));
        g_app.orig_pad_edit_proc = (WNDPROC)SetWindowLongPtrW(
            g_app.h_pad_edit, GWLP_WNDPROC, (LONG_PTR)pad_edit_sub_proc);

        /* Tooltips for Sticky Pad icon buttons */
        g_app.h_pad_tt = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
                                         WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                         CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                         g_app.h_pad_wnd, NULL, hi, NULL);
        if (g_app.h_pad_tt) {
            SendMessageW(g_app.h_pad_tt, TTM_ACTIVATE, TRUE, 0);
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_prev,
                                TR(L"\u524D\u306E\u30E1\u30E2\u3078\u3081\u304F\u308B [\u2190]", L"Previous Note [\u2190]"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_next,
                                TR(L"\u6B21\u306E\u30E1\u30E2\u3078\u3081\u304F\u308B [\u2192]", L"Next Note [\u2192]"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_new,
                                TR(L"\u65B0\u3057\u3044\u767D\u7D19\u306E\u4ED8\u7B8B\u3092\u958B\u304F", L"New Blank Sticky Note"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_drop,
                                TR(L"\u4FDD\u5B58\u3057\u3066\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3078\u653E\u308A\u8FBC\u307F\u3001\u65B0\u3057\u3044\u4ED8\u7B8B\u3092\u958B\u304F [Ctrl+Enter]",
                                   L"Save Note to Project & Start New [Ctrl+Enter]"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_srch_btn,
                                TR(L"\u30E1\u30E2\u3092\u691C\u7D22\u30FB\u7D5E\u308A\u8FBC\u307F [Ctrl+F]", L"Search / Filter Notes [Ctrl+F]"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_srch_clr,
                                TR(L"\u691C\u7D22\u3092\u30AF\u30EA\u30A2 (\u7A7A\u306E\u3068\u304D\u306F\u691C\u7D22\u6B04\u3092\u9589\u3058\u308B)", L"Clear Search (or close bar when empty)"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_srch_hist,
                                TR(L"\u691C\u7D22\u5C65\u6B74\u304B\u3089\u9078\u629E", L"Search History"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_sort,
                                TR(L"\u7D19\u675F\u306E\u4E26\u3073\u9806\u3092\u5207\u66FF (\u66F4\u65B0\u65E5 / \u4F5C\u6210\u65E5 / \u30BF\u30A4\u30C8\u30EB / \u30EA\u30F3\u30AF\u6570 / \u6700\u8FD1\u898B\u305F\u9806)",
                                   L"Change Sort Order (Updated / Created / Title / Links / Recent)"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_col,
                                TR(L"\u4ED8\u7B8B\u306E\u8272\u3092\u5207\u66FF (6\u8272)", L"Cycle Sticky Color (6 colors)"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_alp,
                                TR(L"\u900F\u904E\u5EA6\u3092\u5207\u66FF (3\u6BB5\u968E)", L"Cycle Opacity (3 levels)"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_top,
                                TR(L"\u7DE8\u96C6 \u21D4 \u30EC\u30F3\u30C0\u30EA\u30F3\u30B0\u8868\u793A \u3092\u5207\u66FF (\u7DE8\u96C6\u4E2D\u306F\u4FDD\u5B58\u3057\u3066\u8868\u793A\u3078\u623B\u308B) [\u30C0\u30D6\u30EB\u30AF\u30EA\u30C3\u30AF / Esc]",
                                   L"Toggle Edit / Rendered View (saves when returning to view) [Double-click / Esc]"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_cls,
                                TR(L"\u7D19\u675F\u4ED8\u7B8B\u3092\u9589\u3058\u308B (\u30D8\u30C3\u30C0\u30FC\u3092\u30C0\u30D6\u30EB\u30AF\u30EA\u30C3\u30AF\u3067\u30DC\u30BF\u30F3\u975E\u8868\u793A)",
                                   L"Hide Sticky Pad (Double-click header for minimal view)"));
            add_toolbar_tooltip(g_app.h_pad_tt, g_app.h_pad_wnd, g_app.h_pad_stat,
                                TR(L"\u30AF\u30EA\u30C3\u30AF\u3067\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u5207\u66FF", L"Click to Switch Project"));
            {
                TOOLINFOW ti;
                memset(&ti, 0, sizeof(ti));
                ti.cbSize = sizeof(ti);
                ti.uFlags = TTF_SUBCLASS;
                ti.hwnd = g_app.h_pad_wnd;
                ti.uId = 9001;
                ti.lpszText = L"";
                SendMessageW(g_app.h_pad_tt, TTM_SETMAXTIPWIDTH, 0, 420);
                SendMessageW(g_app.h_pad_tt, TTM_ADDTOOLW, 0, (LPARAM)&ti);
            }
        }

        g_app.pad_is_new = (g_app.pad_order_cnt > 0) ? 0 : 1;
        g_app.pad_pos = 0;
        pad_apply_style(g_app.h_pad_wnd);
        pad_layout(g_app.h_pad_wnd);
        if (!pad_register_drop_target(g_app.h_pad_wnd))
            DragAcceptFiles(g_app.h_pad_wnd, TRUE);
        pad_register_drop_target(g_app.h_pad_edit);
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
    if (g_app.hbr_pad_bg)   DeleteObject(g_app.hbr_pad_bg);
    if (g_app.hbr_pad_hdr)  DeleteObject(g_app.hbr_pad_hdr);
    if (g_app.hbr_pad_body) DeleteObject(g_app.hbr_pad_body);
    g_app.hbr_edit_bg = CreateSolidBrush(g_app.rctx.th.card_bg);
    g_app.hbr_bar_bg  = CreateSolidBrush(g_app.rctx.th.panel_bg);
    g_app.hbr_pad_bg  = CreateSolidBrush(g_app.rctx.th.pad_bg);
    if (g_app.h_pad_edit) InvalidateRect(g_app.h_pad_edit, NULL, TRUE);
    if (g_app.h_help_edit) InvalidateRect(g_app.h_help_edit, NULL, TRUE);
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
                         ? g_app.projects[g_app.cur_proj].name : L"draft";
    const wchar_t *lock_pfx = g_app.store.is_vault ? L"[LOCK] " : L"";
    if (g_app.on_home || g_app.cur_page < 0 || g_app.cur_page >= g_app.store.count) {
        _snwprintf(buf, 511, L"%ls [%ls%ls] (%d pages)", APP_TITLE, lock_pfx, pname, g_app.store.count);
    } else {
        _snwprintf(buf, 511, L"%ls%ls - [%ls%ls] - %ls",
                   g_app.store.pages[g_app.cur_page].title,
                   g_app.dirty ? L" *" : L"",
                   lock_pfx, pname,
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
        if (g_app.ui_lang)
            _snwprintf(sb, 255, L" Pages: %d  |  Default Format: %ls  |  notes: %ls",
                       g_app.store.count, ext_lbl, g_app.store.notes_dir);
        else
            _snwprintf(sb, 255, L" \u30DA\u30FC\u30B8\u6570: %d  |  \u65B0\u898F\u4FDD\u5B58\u5F62\u5F0F: %ls  |  notes: %ls",
                       g_app.store.count, ext_lbl, g_app.store.notes_dir);
    } else {
        const CsPage *p = &g_app.store.pages[g_app.cur_page];
        if (g_app.ui_lang)
            _snwprintf(sb, 255, L" %ls%ls  |  Links: %d / Backlinks: %d  |  Ctrl+V: Paste Image / F3: Jump Link",
                       p->filename, g_app.dirty ? L" (Modified)" : L" (Saved)",
                       p->link_cnt, p->backlink_cnt);
        else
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
    {
        int ti;
        for (ti = 0; ti < CS_THEME_COUNT; ti++) {
            CheckMenuItem(g_app.h_menubar, (UINT)(IDM_THEME_BASE + ti),
                          MF_BYCOMMAND | (g_app.theme_id == ti ? MF_CHECKED : MF_UNCHECKED));
        }
    }
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_TREE,     MF_BYCOMMAND | (g_app.show_tree ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_RIGHTBAR, MF_BYCOMMAND | (g_app.show_right_sidebar ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_HOMELIST, MF_BYCOMMAND | (g_app.home_list_mode == 1 ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_CALENDAR, MF_BYCOMMAND | (g_app.home_list_mode == 2 ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_HOME_HOWM, MF_BYCOMMAND | (g_app.home_howm_show ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_VIEW_BEVEL, MF_BYCOMMAND | (g_app.bevel_style ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_CLIP_WATCH, MF_BYCOMMAND | (g_app.clip_watch ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_TRAY_MIN,   MF_BYCOMMAND | (g_app.tray_minimize ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_SEARCH_CREATE, MF_BYCOMMAND | (g_app.search_enter_create ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_EXT_MD,     MF_BYCOMMAND | (g_app.store.default_ext == CS_EXT_MD  ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_EXT_SB,     MF_BYCOMMAND | (g_app.store.default_ext == CS_EXT_SB  ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_EXT_TXT,    MF_BYCOMMAND | (g_app.store.default_ext == CS_EXT_TXT ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_LANG_JA,    MF_BYCOMMAND | (g_app.ui_lang == 0 ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(g_app.h_menubar, IDM_LANG_EN,    MF_BYCOMMAND | (g_app.ui_lang == 1 ? MF_CHECKED : MF_UNCHECKED));
    {
        int on_page = (!g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count);
        int pinned = on_page ? g_app.store.pages[g_app.cur_page].pinned : 0;
        CheckMenuItem(g_app.h_menubar, IDM_VIEW_PIN, MF_BYCOMMAND | (pinned ? MF_CHECKED : MF_UNCHECKED));
        EnableMenuItem(g_app.h_menubar, IDM_VIEW_PIN, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_DELETE_PAGE, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_DUPLICATE_PAGE, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_EXPORT_TEXTPACK, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_MOVE_TO_PROJ, MF_BYCOMMAND | ((on_page && g_app.proj_cnt > 1) ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_ATTACH_FILE, MF_BYCOMMAND | (on_page ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(g_app.h_menubar, IDM_OPEN_EXT_ED, MF_BYCOMMAND | ((on_page || g_app.store.count > 0) ? MF_ENABLED : MF_GRAYED));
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
    {
        int fi;
        for (fi = 0; fi < FMT_BTN_COUNT; fi++)
            if (g_app.h_fmt[fi]) InvalidateRect(g_app.h_fmt[fi], NULL, FALSE);
        for (fi = 0; fi < READ_BTN_COUNT; fi++)
            if (g_app.h_read_btn[fi]) InvalidateRect(g_app.h_read_btn[fi], NULL, FALSE);
    }
    if (g_app.h_view)  InvalidateRect(g_app.h_view,  NULL, FALSE);
    if (g_app.h_list_btn) InvalidateRect(g_app.h_list_btn, NULL, FALSE);
    if (g_app.h_pin)   InvalidateRect(g_app.h_pin,   NULL, FALSE);
    if (g_app.h_theme) InvalidateRect(g_app.h_theme, NULL, FALSE);
    if (g_app.h_help_btn) InvalidateRect(g_app.h_help_btn, NULL, FALSE);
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
    if (g_app.h_tools_btn) InvalidateRect(g_app.h_tools_btn, NULL, FALSE);
    if (g_app.h_set_btn)   InvalidateRect(g_app.h_set_btn,   NULL, FALSE);
    if (g_app.h_fmt_more)  InvalidateRect(g_app.h_fmt_more,  NULL, FALSE);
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
                } else if (t < le && buf[t] == L'|') {
                    /* Markdown table row: monospace + highlight pipe separators */
                    int is_sep = 1;
                    LONG p;
                    for (p = t; p < le; p++) {
                        if (buf[p] != L'|' && buf[p] != L'-' && buf[p] != L':' && buf[p] != L' ' && buf[p] != L'\t') {
                            is_sep = 0; break;
                        }
                    }
                    re_set_range_fmt(t, le, CFM_FACE | CFM_SIZE | CFM_COLOR, 0, 200,
                                     is_sep ? th->text_dim : th->text, L"Consolas");
                    if (!is_sep) {
                        for (p = t; p < le; p++) {
                            if (buf[p] == L'|')
                                re_set_range_fmt(p, p + 1, CFM_COLOR, 0, 200, th->link, NULL);
                        }
                    }
                } else if (le - t >= 6 && _wcsnicmp(buf + t, L"table:", 6) == 0) {
                    re_set_range_fmt(t, le, CFM_FACE | CFM_SIZE | CFM_BOLD | CFM_COLOR, CFE_BOLD, 200, th->link, L"Consolas");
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

static void undo_clear(void)
{
    int i;
    for (i = 0; i < g_app.undo_cnt; i++) {
        free(g_app.undo_buf[i].text);
        g_app.undo_buf[i].text = NULL;
    }
    g_app.undo_cnt = 0;
    g_app.undo_pos = -1;
}

static void undo_push(const wchar_t *txt, DWORD s, DWORD e, int allow_coalesce)
{
    DWORD now = GetTickCount();
    const wchar_t *src = txt ? txt : L"";
    int i;

    if (g_app.undo_pos >= 0 && g_app.undo_pos < g_app.undo_cnt &&
        g_app.undo_buf[g_app.undo_pos].text &&
        wcscmp(g_app.undo_buf[g_app.undo_pos].text, src) == 0) {
        return;
    }

    /* Discard redo tail */
    for (i = g_app.undo_pos + 1; i < g_app.undo_cnt; i++) {
        free(g_app.undo_buf[i].text);
        g_app.undo_buf[i].text = NULL;
    }
    g_app.undo_cnt = g_app.undo_pos + 1;

    /* Coalesce rapid single-char typing within 600ms into one undo step */
    if (allow_coalesce && g_app.undo_pos > 0 && (now - g_app.undo_buf[g_app.undo_pos].tick) < 600) {
        size_t old_len = g_app.undo_buf[g_app.undo_pos].text ? wcslen(g_app.undo_buf[g_app.undo_pos].text) : 0;
        size_t new_len = wcslen(src);
        ptrdiff_t diff = (ptrdiff_t)new_len - (ptrdiff_t)old_len;
        if (diff >= -2 && diff <= 2 && wcschr(src + (s > 0 ? s - 1 : 0), L'\n') == NULL) {
            wchar_t *dup = _wcsdup(src);
            if (dup) {
                free(g_app.undo_buf[g_app.undo_pos].text);
                g_app.undo_buf[g_app.undo_pos].text = dup;
                g_app.undo_buf[g_app.undo_pos].s = s;
                g_app.undo_buf[g_app.undo_pos].e = e;
                g_app.undo_buf[g_app.undo_pos].tick = now;
                return;
            }
        }
    }

    if (g_app.undo_cnt >= UNDO_MAX) {
        free(g_app.undo_buf[0].text);
        memmove(&g_app.undo_buf[0], &g_app.undo_buf[1], (UNDO_MAX - 1) * sizeof(UndoSnap));
        g_app.undo_cnt = UNDO_MAX - 1;
        g_app.undo_pos = g_app.undo_cnt - 1;
    }

    {
        wchar_t *dup = _wcsdup(src);
        if (!dup) return;
        g_app.undo_buf[g_app.undo_cnt].text = dup;
        g_app.undo_buf[g_app.undo_cnt].s = s;
        g_app.undo_buf[g_app.undo_cnt].e = e;
        g_app.undo_buf[g_app.undo_cnt].tick = now;
        g_app.undo_pos = g_app.undo_cnt;
        g_app.undo_cnt++;
    }
}

static void editor_restore_undo_snap(int pos)
{
    if (g_app.on_home || !g_app.h_editor) return;
    if (pos < 0 || pos >= g_app.undo_cnt || !g_app.undo_buf[pos].text) return;
    g_app.undo_pos = pos;
    g_app.in_style_update = 1;
    SetWindowTextW(g_app.h_editor, g_app.undo_buf[pos].text);
    SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)g_app.undo_buf[pos].s, (LPARAM)g_app.undo_buf[pos].e);
    g_app.in_style_update = 0;
    apply_wysiwyg_styles();
    sync_live_preview_from_editor();
    g_app.dirty = 1;
    SetTimer(g_app.hwnd, TIMER_AUTOSAVE, 450, NULL);
    update_window_title();
    update_status_bar();
}

static void editor_do_undo(void)
{
    if (g_app.undo_pos > 0)
        editor_restore_undo_snap(g_app.undo_pos - 1);
}

static void editor_do_redo(void)
{
    if (g_app.undo_pos + 1 < g_app.undo_cnt)
        editor_restore_undo_snap(g_app.undo_pos + 1);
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
    if (g_app.store.is_vault) {
        MessageBoxW(g_app.hwnd,
                    L"\u6697\u53F7\u5316\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u306F\u5E73\u6587\u4FDD\u8B77\u306E\u305F\u3081\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u306F\u958B\u3051\u307E\u305B\u3093\u3002",
                    APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }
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

static void do_select_external_viewer(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2];
    wcsncpy(path, g_app.ext_viewer, MAX_PATH * 2 - 1);
    path[MAX_PATH * 2 - 1] = L'\0';
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"Executable (*.exe;*.cmd;*.bat)\0*.exe;*.cmd;*.bat\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        wcsncpy(g_app.ext_viewer, path, MAX_PATH * 2 - 1);
        g_app.ext_viewer[MAX_PATH * 2 - 1] = L'\0';
        save_ini();
    }
}

static void open_image_in_external_viewer(const wchar_t *img_path)
{
    const wchar_t *q;
    if (!img_path || !img_path[0]) return;
    for (q = img_path; *q; q++) {
        if (*q < 0x20 || *q == L'"') return;
    }

    if (!g_app.ext_viewer[0]) {
        ShellExecuteW(g_app.hwnd, L"open", img_path, NULL, g_app.store.notes_dir, SW_SHOWNORMAL);
        return;
    }

    {
        wchar_t cmd[MAX_PATH * 6];
        const wchar_t *p = g_app.ext_viewer;
        size_t o = 0, cap = MAX_PATH * 6 - 1;
        size_t flen = wcslen(img_path);
        int replaced = 0;

        if (wcschr(p, L' ') && p[0] != L'"' && !wcsstr(p, L"%s") && !wcsstr(p, L"%1") &&
            GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) {
            _snwprintf(cmd, cap, L"\"%ls\" \"%ls\"", p, img_path);
            cmd[cap] = L'\0';
        } else {
            while (*p && o < cap) {
                if (p[0] == L'%' && (p[1] == L's' || p[1] == L'1')) {
                    if (o + flen < cap) {
                        memcpy(cmd + o, img_path, flen * sizeof(wchar_t));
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
                memcpy(cmd + o, img_path, flen * sizeof(wchar_t));
                o += flen;
                cmd[o++] = L'"';
            }
            cmd[o] = L'\0';
        }

        {
            STARTUPINFOW si;
            PROCESS_INFORMATION pi;
            memset(&si, 0, sizeof(si));
            si.cb = sizeof(si);
            if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, 0, NULL,
                               g_app.store.notes_dir, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            } else {
                ShellExecuteW(g_app.hwnd, L"open", g_app.ext_viewer, img_path,
                              g_app.store.notes_dir, SW_SHOWNORMAL);
            }
        }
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

static void draw_bevel_rect(HDC hdc, const RECT *r, COLORREF fill, int sunken, int is_dark)
{
    COLORREF hi  = is_dark ? RGB(96, 102, 118) : RGB(255, 255, 255);
    COLORREF lo1 = is_dark ? RGB(10, 12, 16)   : RGB(64, 64, 64);
    COLORREF lo2 = is_dark ? RGB(24, 28, 36)   : RGB(136, 136, 136);
    HBRUSH br = CreateSolidBrush(fill);
    HPEN p_tl = CreatePen(PS_SOLID, 1, sunken ? lo1 : hi);
    HPEN p_br = CreatePen(PS_SOLID, 1, sunken ? hi  : lo1);
    HPEN p_in = CreatePen(PS_SOLID, 1, sunken ? lo2 : lo2);
    HGDIOBJ op;

    FillRect(hdc, r, br);
    DeleteObject(br);

    op = SelectObject(hdc, p_tl);
    MoveToEx(hdc, r->left, r->bottom - 1, NULL);
    LineTo(hdc, r->left, r->top);
    LineTo(hdc, r->right - 1, r->top);

    SelectObject(hdc, p_br);
    MoveToEx(hdc, r->right - 1, r->top, NULL);
    LineTo(hdc, r->right - 1, r->bottom - 1);
    LineTo(hdc, r->left - 1, r->bottom - 1);

    SelectObject(hdc, p_in);
    if (sunken) {
        MoveToEx(hdc, r->left + 1, r->bottom - 2, NULL);
        LineTo(hdc, r->left + 1, r->top + 1);
        LineTo(hdc, r->right - 2, r->top + 1);
    } else {
        MoveToEx(hdc, r->right - 2, r->top + 1, NULL);
        LineTo(hdc, r->right - 2, r->bottom - 2);
        LineTo(hdc, r->left, r->bottom - 2);
    }

    SelectObject(hdc, op);
    DeleteObject(p_tl);
    DeleteObject(p_br);
    DeleteObject(p_in);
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

    /* Fill outer corner pixels with toolbar background so rounded corners have no stray dots */
    if (g_app.hbr_bar_bg)
        FillRect(hdc, &rc, g_app.hbr_bar_bg);

    /* Modern flat theme-aware buttons for WYSIWYG formatting toolbar & Read-only action bar */
    if ((id >= IDC_FMT_MODE && id < IDC_FMT_MODE + FMT_BTN_COUNT) ||
        (id >= IDC_READ_EXTED && id < IDC_READ_EXTED + READ_BTN_COUNT) ||
        id == IDC_BTN_TOOLS || id == IDC_BTN_SETTINGS || id == IDC_FMT_MORE) {
        wchar_t lbl[64];
        COLORREF fbg = pressed ? g_app.rctx.th.link : g_app.rctx.th.card_bg;
        COLORREF ffg = pressed ? RGB(255, 255, 255) : g_app.rctx.th.text;
        COLORREF fbd = pressed ? g_app.rctx.th.link : g_app.rctx.th.card_border;
        HBRUSH fbr;
        HPEN fpn;
        HFONT fnt = g_app.hfont_ui;
        HGDIOBJ of;

        if (!pressed) {
            if (id == IDC_FMT_MODE || id == IDC_READ_EXTED) {
                fbg = g_app.rctx.th.hub_badge_bg;
                ffg = g_app.rctx.th.hub_badge_fg;
                fbd = g_app.rctx.th.hub_badge_bg;
            } else if (id == IDC_FMT_HOWM || id == IDC_READ_EDIT) {
                fbg = g_app.rctx.th.hop1_badge_bg;
                ffg = g_app.rctx.th.hop1_badge_fg;
                fbd = g_app.rctx.th.hop1_badge_bg;
            } else if (id == IDC_FMT_HELP || id == IDC_READ_HELP) {
                fbg = g_app.rctx.th.panel_bg;
                ffg = g_app.rctx.th.link;
                fbd = g_app.rctx.th.link;
            }
        }
        if (id == IDC_FMT_BOLD || id == IDC_FMT_H1 || id == IDC_FMT_H2 || id == IDC_FMT_MODE ||
            id == IDC_READ_EXTED || id == IDC_READ_EDIT)
            fnt = g_app.rctx.f_bold;
        else if (id == IDC_FMT_ITALIC)
            fnt = g_app.rctx.f_italic;
        else if (id == IDC_FMT_STRIKE)
            fnt = g_app.rctx.f_strike;
        else if (id == IDC_FMT_UNDER)
            fnt = g_app.rctx.f_under;

        if (g_app.bevel_style) {
            draw_bevel_rect(hdc, &rc, fbg, pressed, g_app.dark_mode);
        } else {
            fbr = CreateSolidBrush(fbg);
            fpn = CreatePen(PS_SOLID, 1, fbd);
            SelectObject(hdc, fbr);
            SelectObject(hdc, fpn);
            RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 6, 6);
            DeleteObject(fbr);
            DeleteObject(fpn);
        }
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, ffg);
        of = SelectObject(hdc, fnt ? fnt : g_app.hfont_ui);
        lbl[0] = L'\0';
        GetWindowTextW(dis->hwndItem, lbl, 63);
        if (pressed) OffsetRect(&rc, 1, 1);
        DrawTextW(hdc, lbl, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, of);
        SelectObject(hdc, old_p);
        SelectObject(hdc, old_b);
        DeleteObject(hbr);
        DeleteObject(hpen_b);
        DeleteObject(hpen);
        DeleteObject(hpen2);
        return;
    }

    if (g_app.bevel_style) {
        draw_bevel_rect(hdc, &rc, bg, pressed, g_app.dark_mode);
    } else {
        RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 6, 6);
    }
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
    } else if (id == IDC_BTN_HOMELIST) {
        HPEN lp = CreatePen(PS_SOLID, 2, (g_app.home_list_mode == 1) ? g_app.rctx.th.link : fg);
        SelectObject(hdc, lp);
        MoveToEx(hdc, cx - 5, cy - 4, NULL); LineTo(hdc, cx + 6, cy - 4);
        MoveToEx(hdc, cx - 5, cy,     NULL); LineTo(hdc, cx + 6, cy);
        MoveToEx(hdc, cx - 5, cy + 4, NULL); LineTo(hdc, cx + 6, cy + 4);
        SelectObject(hdc, hpen);
        DeleteObject(lp);
    } else if (id == IDC_BTN_CALENDAR) {
        COLORREF cc = pressed ? RGB(255, 255, 255) : ((g_app.home_list_mode == 2) ? g_app.rctx.th.link : fg);
        HPEN cp = CreatePen(PS_SOLID, 1, cc);
        HBRUSH cb = CreateSolidBrush(cc);
        RECT topbar = { cx - 6, cy - 5, cx + 7, cy - 2 };
        SelectObject(hdc, cp);
        Rectangle(hdc, cx - 6, cy - 5, cx + 7, cy + 6);
        FillRect(hdc, &topbar, cb);
        MoveToEx(hdc, cx - 3, cy - 7, NULL); LineTo(hdc, cx - 3, cy - 4);
        MoveToEx(hdc, cx + 3, cy - 7, NULL); LineTo(hdc, cx + 3, cy - 4);
        MoveToEx(hdc, cx - 2, cy - 2, NULL); LineTo(hdc, cx - 2, cy + 6);
        MoveToEx(hdc, cx + 2, cy - 2, NULL); LineTo(hdc, cx + 2, cy + 6);
        MoveToEx(hdc, cx - 6, cy + 2, NULL); LineTo(hdc, cx + 7, cy + 2);
        SelectObject(hdc, hpen);
        DeleteObject(cp);
        DeleteObject(cb);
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
        HBRUSH b1 = CreateSolidBrush(g_app.rctx.th.card_pin_bar);
        HBRUSH b2 = CreateSolidBrush(g_app.rctx.th.link);
        HBRUSH b3 = CreateSolidBrush(g_app.rctx.th.hub_badge_bg);
        SelectObject(hdc, hpen);
        Ellipse(hdc, cx - 6, cy - 5, cx + 7, cy + 6);
        SelectObject(hdc, b1);
        Ellipse(hdc, cx - 4, cy - 3, cx, cy + 1);
        SelectObject(hdc, b2);
        Ellipse(hdc, cx + 1, cy - 3, cx + 5, cy + 1);
        SelectObject(hdc, b3);
        Ellipse(hdc, cx - 2, cy + 1, cx + 2, cy + 5);
        SelectObject(hdc, old_b);
        DeleteObject(b1);
        DeleteObject(b2);
        DeleteObject(b3);
    } else if (id == IDC_BTN_HELP) {
        HFONT of = (HFONT)SelectObject(hdc, g_app.rctx.f_bold ? g_app.rctx.f_bold : g_app.hfont_ui);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, pressed ? RGB(255, 255, 255) : g_app.rctx.th.link);
        DrawTextW(hdc, L"?", -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, of);
    } else if (id == IDC_BTN_SRCH_CLR) {
        int has_q = (g_app.query_text[0] != L'\0');
        HPEN xp = CreatePen(PS_SOLID, has_q ? 2 : 1,
                            pressed ? RGB(255, 255, 255) : (has_q ? fg : g_app.rctx.th.text_dim));
        SelectObject(hdc, xp);
        MoveToEx(hdc, cx - 3, cy - 3, NULL); LineTo(hdc, cx + 4, cy + 4);
        MoveToEx(hdc, cx + 3, cy - 3, NULL); LineTo(hdc, cx - 4, cy + 4);
        SelectObject(hdc, hpen);
        DeleteObject(xp);
    } else if (id == IDC_BTN_SRCH_HIST) {
        int has_h = (g_app.filter_hist_cnt > 0);
        COLORREF tc = pressed ? RGB(255, 255, 255) : (has_h ? fg : g_app.rctx.th.text_dim);
        HBRUSH tb = CreateSolidBrush(tc);
        HPEN tp = CreatePen(PS_SOLID, 1, tc);
        POINT pts[3];
        pts[0].x = cx - 4; pts[0].y = cy - 2;
        pts[1].x = cx + 4; pts[1].y = cy - 2;
        pts[2].x = cx;     pts[2].y = cy + 3;
        SelectObject(hdc, tb);
        SelectObject(hdc, tp);
        Polygon(hdc, pts, 3);
        SelectObject(hdc, hpen);
        SelectObject(hdc, old_b);
        DeleteObject(tb);
        DeleteObject(tp);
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
    refresh_home_howm();
    if (g_app.on_home) {
        layout_controls();
        InvalidateRect(g_app.hwnd, NULL, FALSE);
    } else {
        InvalidateRect(g_app.hwnd, &g_app.rc_grid, FALSE);
    }
}

static void filter_hist_add(const wchar_t *raw_q)
{
    wchar_t q[256];
    const wchar_t *s = raw_q;
    size_t len;
    int i, found = -1;

    if (!s) return;
    while (*s && iswspace(*s)) s++;
    wcsncpy(q, s, 255);
    q[255] = L'\0';
    len = wcslen(q);
    while (len > 0 && iswspace(q[len - 1])) q[--len] = L'\0';
    if (!q[0]) return;

    for (i = 0; i < g_app.filter_hist_cnt; i++) {
        if (wcscmp(g_app.filter_hist[i], q) == 0) {
            found = i;
            break;
        }
    }
    if (found == 0) return;
    if (found > 0) {
        for (i = found; i > 0; i--)
            wcscpy(g_app.filter_hist[i], g_app.filter_hist[i - 1]);
        wcscpy(g_app.filter_hist[0], q);
    } else {
        int move_n = g_app.filter_hist_cnt;
        if (move_n >= MAX_FILTER_HIST) move_n = MAX_FILTER_HIST - 1;
        else g_app.filter_hist_cnt++;
        for (i = move_n; i > 0; i--)
            wcscpy(g_app.filter_hist[i], g_app.filter_hist[i - 1]);
        wcscpy(g_app.filter_hist[0], q);
    }
    save_ini();
    if (g_app.h_srch_hist) InvalidateRect(g_app.h_srch_hist, NULL, TRUE);
}

static void filter_hist_remove(int idx)
{
    int i;
    if (idx < 0 || idx >= g_app.filter_hist_cnt) return;
    for (i = idx; i < g_app.filter_hist_cnt - 1; i++)
        wcscpy(g_app.filter_hist[i], g_app.filter_hist[i + 1]);
    g_app.filter_hist_cnt--;
    g_app.filter_hist[g_app.filter_hist_cnt][0] = L'\0';
    save_ini();
    if (g_app.h_srch_hist) InvalidateRect(g_app.h_srch_hist, NULL, TRUE);
}

static void filter_hist_clear_all(void)
{
    if (g_app.filter_hist_cnt <= 0) return;
    g_app.filter_hist_cnt = 0;
    save_ini();
    if (g_app.h_srch_hist) InvalidateRect(g_app.h_srch_hist, NULL, TRUE);
}

static void escape_menu_text(const wchar_t *src, wchar_t *dst, size_t cap)
{
    size_t di = 0;
    if (!dst || cap == 0) return;
    while (src && *src && di + 1 < cap) {
        if (*src == L'&') {
            if (di + 2 >= cap) break;
            dst[di++] = L'&';
            dst[di++] = L'&';
        } else {
            dst[di++] = *src;
        }
        src++;
    }
    dst[di] = L'\0';
}

static void filter_apply_text(const wchar_t *q)
{
    KillTimer(g_app.hwnd, TIMER_FILTER_HIST);
    if (!q) q = L"";
    wcsncpy(g_app.query_text, q, 255);
    g_app.query_text[255] = L'\0';
    if (g_app.h_srch)
        SetWindowTextW(g_app.h_srch, g_app.query_text);
    if (g_app.query_text[0]) {
        filter_hist_add(g_app.query_text);
        if (!g_app.on_home) show_home();
        else refresh_query();
    } else {
        refresh_query();
    }
    if (g_app.h_srch_clr) InvalidateRect(g_app.h_srch_clr, NULL, TRUE);
}

static void show_filter_history_menu(void)
{
    HMENU hm = CreatePopupMenu();
    RECT rc;
    int i, cmd;
    if (!hm) return;

    if (g_app.filter_hist_cnt == 0) {
        AppendMenuW(hm, MF_STRING | MF_GRAYED, 0, L"(\u30D5\u30A3\u30EB\u30BF\u5C65\u6B74\u306F\u3042\u308A\u307E\u305B\u3093)");
    } else {
        HMENU hdel = CreatePopupMenu();
        for (i = 0; i < g_app.filter_hist_cnt; i++) {
            wchar_t esc[520], del_lbl[540];
            escape_menu_text(g_app.filter_hist[i], esc, 520);
            AppendMenuW(hm, MF_STRING, (UINT_PTR)(IDM_SRCH_HIST_BASE + i), esc);
            if (hdel) {
                _snwprintf(del_lbl, 539, L"\u00D7 %ls", esc);
                del_lbl[539] = L'\0';
                AppendMenuW(hdel, MF_STRING, (UINT_PTR)(IDM_SRCH_HIST_DEL_BASE + i), del_lbl);
            }
        }
        AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
        if (hdel)
            AppendMenuW(hm, MF_POPUP, (UINT_PTR)hdel, L"\u5C65\u6B74\u3092\u500B\u5225\u524A\u9664");
        AppendMenuW(hm, MF_STRING, IDM_SRCH_HIST_CLEAR, L"\u5C65\u6B74\u3092\u3059\u3079\u3066\u524A\u9664");
    }

    if (g_app.h_srch)
        GetWindowRect(g_app.h_srch, &rc);
    else
        GetWindowRect(g_app.hwnd, &rc);

    cmd = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                         rc.left, rc.bottom + 1, 0, g_app.hwnd, NULL);
    DestroyMenu(hm);

    if (cmd >= IDM_SRCH_HIST_BASE && cmd < IDM_SRCH_HIST_BASE + g_app.filter_hist_cnt) {
        int idx = cmd - IDM_SRCH_HIST_BASE;
        if (GetKeyState(VK_SHIFT) & 0x8000) {
            filter_hist_remove(idx);
        } else {
            wchar_t sel[256];
            wcsncpy(sel, g_app.filter_hist[idx], 255);
            sel[255] = L'\0';
            filter_apply_text(sel);
        }
    } else if (cmd >= IDM_SRCH_HIST_DEL_BASE && cmd < IDM_SRCH_HIST_DEL_BASE + g_app.filter_hist_cnt) {
        filter_hist_remove(cmd - IDM_SRCH_HIST_DEL_BASE);
    } else if (cmd == IDM_SRCH_HIST_CLEAR) {
        filter_hist_clear_all();
    }
}

static void show_home(void)
{
    ac_close();
    flush_current_page();
    if (g_app.view_mode == VIEW_EDIT)
        g_app.view_mode = VIEW_READ;
    g_app.on_home = 1;
    g_app.cur_page = -1;
    refresh_query();
    refresh_tree();
    layout_controls();
    update_toolbar_labels();
    update_menu_checks();
    update_window_title();
    InvalidateRect(g_app.hwnd, NULL, FALSE);
}

static void open_page_by_index(int idx, int push_hist);

static void navigate_adjacent_page(int delta)
{
    int i, pos = -1, next_pos;
    if (g_app.query_cnt <= 0) return;
    if (g_app.on_home) {
        next_pos = (delta > 0) ? 0 : (g_app.query_cnt - 1);
        open_page_by_index(g_app.query_idx[next_pos], 1);
        return;
    }
    for (i = 0; i < g_app.query_cnt; i++) {
        if (g_app.query_idx[i] == g_app.cur_page) {
            pos = i;
            break;
        }
    }
    if (pos < 0) {
        next_pos = (delta > 0) ? 0 : (g_app.query_cnt - 1);
    } else {
        next_pos = pos + delta;
        if (next_pos < 0 || next_pos >= g_app.query_cnt) return;
    }
    open_page_by_index(g_app.query_idx[next_pos], 1);
}

static void open_page_by_index(int idx, int push_hist)
{
    if (idx < 0 || idx >= g_app.store.count) return;
    ac_close();
    flush_current_page();
    if (g_app.view_mode == VIEW_EDIT)
        g_app.view_mode = VIEW_READ;

    g_app.on_home = 0;
    g_app.cur_page = idx;
    g_app.dirty = 0;
    g_app.prev_scroll = 0;
    g_app.hops_scroll = 0;
    cs_store_record_access(&g_app.store, idx);
    if (GetFocus() != g_app.h_tree)
        refresh_tree();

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
    undo_clear();
    undo_push(g_app.store.pages[idx].body ? g_app.store.pages[idx].body : L"", 0, 0, 0);
    apply_wysiwyg_styles();
    record_cur_file_mtime();
    free(g_app.live_text);
    g_app.live_text = _wcsdup(g_app.store.pages[idx].body ? g_app.store.pages[idx].body : L"");
    cs_hop_result_free(&g_app.hops);
    cs_store_get_hops(&g_app.store, idx, &g_app.hops);

    layout_controls();
    update_toolbar_labels();
    update_menu_checks();
    update_window_title();
    if (g_app.view_mode != VIEW_READ)
        SetFocus(g_app.h_editor);
    InvalidateRect(g_app.hwnd, NULL, FALSE);
}

static int is_local_file_path_str(const wchar_t *s)
{
    if (!s || !s[0]) return 0;
    if (iswalpha(s[0]) && s[1] == L':' && (s[2] == L'\\' || s[2] == L'/')) return 1;
    if (s[0] == L'\\' && s[1] == L'\\') return 1;
    if (_wcsnicmp(s, L"file://", 7) == 0) return 1;
    return 0;
}

static void launch_local_file_path(const wchar_t *raw)
{
    wchar_t path[MAX_PATH * 2];
    const wchar_t *s = raw;
    size_t i;
    if (!s || !s[0]) return;
    if (_wcsnicmp(s, L"file:///", 8) == 0) s += 8;
    else if (_wcsnicmp(s, L"file://", 7) == 0) s += 7;
    wcsncpy(path, s, MAX_PATH * 2 - 1);
    path[MAX_PATH * 2 - 1] = L'\0';
    for (i = 0; path[i]; i++) {
        if (path[i] == L'/') path[i] = L'\\';
    }
    ShellExecuteW(g_app.hwnd, L"open", path, NULL, NULL, SW_SHOWNORMAL);
}

static void insert_file_path_link(const wchar_t *fpath)
{
    wchar_t tok[MAX_PATH * 2 + 16];
    if (!fpath || !fpath[0] || g_app.on_home || g_app.cur_page < 0 || g_app.cur_page >= g_app.store.count)
        return;
    _snwprintf(tok, MAX_PATH * 2 + 15, L"\r\n[%ls]\r\n", fpath);
    tok[MAX_PATH * 2 + 15] = L'\0';

    if (g_app.view_mode != VIEW_READ && g_app.h_editor) {
        SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)tok);
        g_app.dirty = 1;
        flush_current_page();
    } else {
        const wchar_t *old_b = g_app.store.pages[g_app.cur_page].body ? g_app.store.pages[g_app.cur_page].body : L"";
        size_t olen = wcslen(old_b);
        size_t tlen = wcslen(tok);
        wchar_t *nb = (wchar_t *)malloc((olen + tlen + 4) * sizeof(wchar_t));
        if (nb) {
            wchar_t *old_copy = _wcsdup(old_b);
            memcpy(nb, old_b, olen * sizeof(wchar_t));
            memcpy(nb + olen, tok, (tlen + 1) * sizeof(wchar_t));
            cs_store_save_page(&g_app.store, g_app.cur_page, nb);
            if (!g_app.store.is_vault)
                db_cache_record_save(&g_app.db, &g_app.store.pages[g_app.cur_page], old_copy);
            free(old_copy);
            free(nb);
            open_page_by_index(g_app.cur_page, 0);
        }
    }
}

static void open_page_by_title(const wchar_t *title, int push_hist)
{
    int idx;
    if (!title || !title[0]) return;
    if (_wcsnicmp(title, L"http://", 7) == 0 || _wcsnicmp(title, L"https://", 8) == 0) {
        ShellExecuteW(g_app.hwnd, L"open", title, NULL, NULL, SW_SHOWNORMAL);
        return;
    }
    if (is_local_file_path_str(title)) {
        launch_local_file_path(title);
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
        int is_new = 0;
        wchar_t init_body[64];
        make_new_page_initial_body(init_body, 64);
        idx = cs_store_create_or_open(&g_app.store, title, init_body);
        if (g_app.store.count != prev_cnt) {
            is_new = 1;
            refresh_tree();
        }
        if (idx >= 0) {
            open_page_by_index(idx, push_hist);
            if (is_new && g_app.view_mode == VIEW_READ) {
                g_app.view_mode = VIEW_EDIT;
                layout_controls();
                update_toolbar_labels();
                update_menu_checks();
                InvalidateRect(g_app.hwnd, NULL, FALSE);
            }
            if (is_new && g_app.h_editor && g_app.view_mode != VIEW_READ) {
                int elen = GetWindowTextLengthW(g_app.h_editor);
                SetFocus(g_app.h_editor);
                SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)elen, (LPARAM)elen);
            }
        }
    }
}

static void calendar_ensure_ym(void)
{
    if (g_app.cal_year < 1970 || g_app.cal_month < 1 || g_app.cal_month > 12) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        g_app.cal_year  = st.wYear;
        g_app.cal_month = st.wMonth;
    }
}

static void calendar_shift_month(int delta)
{
    calendar_ensure_ym();
    if (delta == 0) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        g_app.cal_year  = st.wYear;
        g_app.cal_month = st.wMonth;
    } else {
        g_app.cal_month += delta;
        while (g_app.cal_month < 1)  { g_app.cal_month += 12; g_app.cal_year--; }
        while (g_app.cal_month > 12) { g_app.cal_month -= 12; g_app.cal_year++; }
    }
    g_app.grid_hover_page = -1;
    InvalidateRect(g_app.hwnd, &g_app.rc_grid, FALSE);
    if (!IsRectEmpty(&g_app.rc_minical))
        InvalidateRect(g_app.hwnd, &g_app.rc_minical, FALSE);
}

static void create_new_page_for_date(int ymd)
{
    int y = ymd / 10000;
    int m = (ymd / 100) % 100;
    int d = ymd % 100;
    wchar_t title[CS_MAX_TITLE], lbl[128];
    if (y < 1970 || m < 1 || m > 12 || d < 1 || d > 31) return;
    _snwprintf(title, CS_MAX_TITLE - 1, L"%04d-%02d-%02d ", y, m, d);
    title[CS_MAX_TITLE - 1] = L'\0';
    _snwprintf(lbl, 127, L"%04d-%02d-%02d \u306E\u65B0\u898F\u30E1\u30E2\u30BF\u30A4\u30C8\u30EB (\u305D\u306E\u307E\u307E OK \u3067\u65E5\u4ED8\u30E1\u30E2\u4F5C\u6210):", y, m, d);
    lbl[127] = L'\0';
    if (prompt_text_dialog_ex(g_app.hwnd, L"\u30AB\u30EC\u30F3\u30C0\u30FC\u304B\u3089\u65B0\u898F\u4F5C\u6210", lbl, title, CS_MAX_TITLE, 0, 1)) {
        size_t len = wcslen(title);
        while (len > 0 && iswspace(title[len - 1])) title[--len] = L'\0';
        if (title[0])
            open_page_by_title(title, 1);
    }
}

static void add_schedule_for_date(int ymd, wchar_t kind)
{
    int y = ymd / 10000;
    int m = (ymd / 100) % 100;
    int d = ymd % 100;
    wchar_t text[CS_MAX_TITLE];
    wchar_t lbl[160], title[32], line[CS_MAX_TITLE + 32];
    const wchar_t *kname = (kind == L'!') ? L"\u7DE0\u5207 (!)"
                         : (kind == L'+') ? L"TODO (+)"
                                          : L"\u4E88\u5B9A (@)";
    int pidx;
    if (y < 1970 || m < 1 || m > 12 || d < 1 || d > 31) return;
    text[0] = L'\0';
    _snwprintf(lbl, 159, L"%04d-%02d-%02d \u306E%ls (\u4F8B: 14:00 \u6253\u3061\u5408\u308F\u305B):", y, m, d, kname);
    lbl[159] = L'\0';
    if (!prompt_text_dialog_ex(g_app.hwnd, L"\u4E88\u5B9A\u30FBTODO \u3092\u8FFD\u52A0", lbl, text, CS_MAX_TITLE, 0, 0))
        return;
    {
        wchar_t *s = text;
        size_t len;
        while (*s && iswspace(*s)) s++;
        if (s != text) memmove(text, s, (wcslen(s) + 1) * sizeof(wchar_t));
        len = wcslen(text);
        while (len > 0 && iswspace(text[len - 1])) text[--len] = L'\0';
        if (!text[0]) return;
    }

    _snwprintf(title, 31, L"%04d-%02d-%02d", y, m, d);
    title[31] = L'\0';
    _snwprintf(line, CS_MAX_TITLE + 31, L"[%04d-%02d-%02d]%lc %ls", y, m, d, kind, text);
    line[CS_MAX_TITLE + 31] = L'\0';

    pidx = cs_store_find(&g_app.store, title);
    if (pidx < 0) {
        pidx = cs_store_create_or_open(&g_app.store, title, line);
        if (pidx >= 0) {
            db_cache_record_save(&g_app.db, &g_app.store.pages[pidx], NULL);
            refresh_tree();
        }
    } else {
        const wchar_t *old_b = g_app.store.pages[pidx].body ? g_app.store.pages[pidx].body : title;
        size_t olen = wcslen(old_b);
        size_t llen = wcslen(line);
        int need_nl = (olen > 0 && old_b[olen - 1] != L'\n');
        wchar_t *nb = (wchar_t *)malloc((olen + llen + 8) * sizeof(wchar_t));
        if (nb) {
            wchar_t *old_copy = _wcsdup(old_b);
            memcpy(nb, old_b, olen * sizeof(wchar_t));
            if (need_nl) {
                nb[olen++] = L'\r';
                nb[olen++] = L'\n';
            }
            memcpy(nb + olen, line, (llen + 1) * sizeof(wchar_t));
            cs_store_save_page(&g_app.store, pidx, nb);
            db_cache_record_save(&g_app.db, &g_app.store.pages[pidx], old_copy);
            free(old_copy);
            free(nb);
        }
    }
    refresh_query();
    InvalidateRect(g_app.hwnd, &g_app.rc_grid, FALSE);
}

static void toggle_calendar_event_done(int pidx, size_t char_offset)
{
    CsPage *pg;
    wchar_t *nb, *old_copy;
    size_t blen;
    if (pidx < 0 || pidx >= g_app.store.count) return;
    pg = &g_app.store.pages[pidx];
    if (!pg->body) return;
    blen = wcslen(pg->body);
    if (char_offset + 12 >= blen) return;
    if (pg->body[char_offset] != L'[' || pg->body[char_offset + 11] != L']') return;
    nb = _wcsdup(pg->body);
    old_copy = _wcsdup(pg->body);
    if (!nb) { free(old_copy); return; }
    nb[char_offset + 12] = (nb[char_offset + 12] == L'.') ? L'@' : L'.';
    cs_store_save_page(&g_app.store, pidx, nb);
    db_cache_record_save(&g_app.db, &g_app.store.pages[pidx], old_copy);
    free(nb);
    free(old_copy);
    refresh_query();
    InvalidateRect(g_app.hwnd, &g_app.rc_grid, FALSE);
}

static void show_calendar_add_menu(int ymd, int sx, int sy)
{
    int y = ymd / 10000;
    int m = (ymd / 100) % 100;
    int d = ymd % 100;
    HMENU hm = CreatePopupMenu();
    wchar_t l1[96], l2[96], l3[96], l4[96];
    int cmd;
    if (!hm) return;
    _snwprintf(l1, 95, TR(L"\u25CF \u4E88\u5B9A\u3092\u8FFD\u52A0 ([%04d-%02d-%02d]@)...", L"\u25CF Add Schedule ([%04d-%02d-%02d]@)..."), y, m, d); l1[95] = L'\0';
    _snwprintf(l2, 95, TR(L"! \u7DE0\u5207\u3092\u8FFD\u52A0 ([%04d-%02d-%02d]!)...", L"! Add Deadline ([%04d-%02d-%02d]!)..."), y, m, d); l2[95] = L'\0';
    _snwprintf(l3, 95, TR(L"\u2610 TODO\u3092\u8FFD\u52A0 ([%04d-%02d-%02d]+)...", L"\u2610 Add TODO ([%04d-%02d-%02d]+)..."), y, m, d); l3[95] = L'\0';
    _snwprintf(l4, 95, TR(L"+ %04d-%02d-%02d \u306E\u65B0\u898F\u30E1\u30E2\u3092\u4F5C\u6210...", L"+ New Note for %04d-%02d-%02d..."), y, m, d); l4[95] = L'\0';
    AppendMenuW(hm, MF_STRING, IDM_CAL_ADD_SCHED, l1);
    AppendMenuW(hm, MF_STRING, IDM_CAL_ADD_DEAD,  l2);
    AppendMenuW(hm, MF_STRING, IDM_CAL_ADD_TODO,  l3);
    AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hm, MF_STRING, IDM_CAL_NEW_HERE,  l4);

    {
        POINT cur;
        RECT wr;
        UINT flags = TPM_RETURNCMD | TPM_TOPALIGN;
        GetCursorPos(&cur);
        GetWindowRect(g_app.hwnd, &wr);
        (void)sx; (void)sy;
        flags |= (cur.x > wr.right - 260) ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
        SetForegroundWindow(g_app.hwnd);
        cmd = TrackPopupMenu(hm, flags, cur.x, cur.y, 0, g_app.hwnd, NULL);
    }
    PostMessageW(g_app.hwnd, WM_NULL, 0, 0);
    DestroyMenu(hm);

    if (cmd == IDM_CAL_ADD_SCHED)      add_schedule_for_date(ymd, L'@');
    else if (cmd == IDM_CAL_ADD_DEAD)  add_schedule_for_date(ymd, L'!');
    else if (cmd == IDM_CAL_ADD_TODO)  add_schedule_for_date(ymd, L'+');
    else if (cmd == IDM_CAL_NEW_HERE)  create_new_page_for_date(ymd);
}

static void show_calendar_day_menu(int ymd, int sx, int sy)
{
    int y = ymd / 10000;
    int m = (ymd / 100) % 100;
    int d = ymd % 100;
    CsCalEntry entries[64];
    int cnt = cs_calendar_collect_day_entries(&g_app.store, g_app.query_idx, g_app.query_cnt,
                                              g_app.sort_mode, g_app.cal_schedule_only,
                                              y, m, d, entries, 64);
    HMENU hm = CreatePopupMenu();
    wchar_t new_lbl[96], sch_lbl[96], dead_lbl[96], todo_lbl[96];
    int i, cmd;
    if (!hm) return;

    for (i = 0; i < cnt; i++) {
        wchar_t esc[520], item_lbl[540];
        escape_menu_text(entries[i].label, esc, 520);
        if (entries[i].is_event) {
            const wchar_t *pfx = (entries[i].kind == L'@') ? L"\u25CF "
                               : (entries[i].kind == L'!') ? L"! "
                               : (entries[i].kind == L'.') ? L"\u2611 "
                                                           : L"\u2610 ";
            _snwprintf(item_lbl, 539, L"%ls%ls", pfx, esc);
            item_lbl[539] = L'\0';
        } else {
            wcsncpy(item_lbl, esc, 539);
            item_lbl[539] = L'\0';
        }
        AppendMenuW(hm, MF_STRING, (UINT_PTR)(IDM_CAL_DAY_BASE + i), item_lbl);
    }
    if (cnt > 0) AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    _snwprintf(sch_lbl,  95, TR(L"\u25CF \u4E88\u5B9A\u3092\u8FFD\u52A0 ([%04d-%02d-%02d]@)...", L"\u25CF Add Schedule ([%04d-%02d-%02d]@)..."), y, m, d); sch_lbl[95] = L'\0';
    _snwprintf(dead_lbl, 95, TR(L"! \u7DE0\u5207\u3092\u8FFD\u52A0 ([%04d-%02d-%02d]!)...", L"! Add Deadline ([%04d-%02d-%02d]!)..."), y, m, d); dead_lbl[95] = L'\0';
    _snwprintf(todo_lbl, 95, TR(L"\u2610 TODO\u3092\u8FFD\u52A0 ([%04d-%02d-%02d]+)...", L"\u2610 Add TODO ([%04d-%02d-%02d]+)..."), y, m, d); todo_lbl[95] = L'\0';
    _snwprintf(new_lbl,  95, TR(L"+ %04d-%02d-%02d \u306E\u65B0\u898F\u30E1\u30E2\u3092\u4F5C\u6210...", L"+ New Note for %04d-%02d-%02d..."), y, m, d); new_lbl[95] = L'\0';
    AppendMenuW(hm, MF_STRING, IDM_CAL_ADD_SCHED, sch_lbl);
    AppendMenuW(hm, MF_STRING, IDM_CAL_ADD_DEAD,  dead_lbl);
    AppendMenuW(hm, MF_STRING, IDM_CAL_ADD_TODO,  todo_lbl);
    AppendMenuW(hm, MF_STRING, IDM_CAL_NEW_HERE,  new_lbl);

    {
        POINT cur;
        RECT wr;
        UINT flags = TPM_RETURNCMD | TPM_TOPALIGN;
        GetCursorPos(&cur);
        GetWindowRect(g_app.hwnd, &wr);
        (void)sx; (void)sy;
        flags |= (cur.x > wr.right - 260) ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
        SetForegroundWindow(g_app.hwnd);
        cmd = TrackPopupMenu(hm, flags, cur.x, cur.y, 0, g_app.hwnd, NULL);
    }
    PostMessageW(g_app.hwnd, WM_NULL, 0, 0);
    DestroyMenu(hm);

    if (cmd >= IDM_CAL_DAY_BASE && cmd < IDM_CAL_DAY_BASE + cnt) {
        int pidx = entries[cmd - IDM_CAL_DAY_BASE].page_idx;
        if (GetKeyState(VK_SHIFT) & 0x8000) open_page_in_external_editor(pidx);
        else open_page_by_index(pidx, 1);
    } else if (cmd == IDM_CAL_ADD_SCHED) {
        add_schedule_for_date(ymd, L'@');
    } else if (cmd == IDM_CAL_ADD_DEAD) {
        add_schedule_for_date(ymd, L'!');
    } else if (cmd == IDM_CAL_ADD_TODO) {
        add_schedule_for_date(ymd, L'+');
    } else if (cmd == IDM_CAL_NEW_HERE) {
        create_new_page_for_date(ymd);
    }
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

static wchar_t *editor_get_line_alloc(int line_idx)
{
    int lstart, llen;
    wchar_t *buf;
    lstart = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)line_idx, 0);
    if (lstart < 0) return _wcsdup(L"");
    llen = (int)SendMessageW(g_app.h_editor, EM_LINELENGTH, (WPARAM)lstart, 0);
    if (llen <= 0) return _wcsdup(L"");
    buf = (wchar_t *)malloc((size_t)(llen + 4) * sizeof(wchar_t));
    if (!buf) return _wcsdup(L"");
    *(WORD *)buf = (WORD)(llen + 2);
    {
        int got = (int)SendMessageW(g_app.h_editor, EM_GETLINE, (WPARAM)line_idx, (LPARAM)buf);
        if (got < 0) got = 0;
        while (got > 0 && (buf[got - 1] == L'\r' || buf[got - 1] == L'\n')) got--;
        buf[got] = L'\0';
    }
    return buf;
}

static void editor_move_line(int dir)
{
    DWORD s = 0, e = 0;
    int line_cnt, l1, l2, first_l, last_l, i;
    int sel_start, sel_end, last_idx, last_len;
    wchar_t **lines;
    int count;
    size_t total_len = 0;
    wchar_t *joined, *p;
    int new_l1, new_l2;

    if (g_app.on_home || !g_app.h_editor) return;
    line_cnt = (int)SendMessageW(g_app.h_editor, EM_GETLINECOUNT, 0, 0);
    if (line_cnt <= 2) return;

    SendMessageW(g_app.h_editor, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
    l1 = (int)SendMessageW(g_app.h_editor, EM_LINEFROMCHAR, (WPARAM)s, 0);
    l2 = (int)SendMessageW(g_app.h_editor, EM_LINEFROMCHAR, (WPARAM)e, 0);
    if (e > s && l2 > l1) {
        int l2s = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)l2, 0);
        if ((int)e == l2s) l2--;
    }

    /* Protect line 0 (page title) */
    if (l1 == 0) return;
    if (dir < 0) {
        if (l1 <= 1) return;
        first_l = l1 - 1;
        last_l  = l2;
        new_l1  = l1 - 1;
        new_l2  = l2 - 1;
    } else {
        if (l2 + 1 >= line_cnt) return;
        first_l = l1;
        last_l  = l2 + 1;
        new_l1  = l1 + 1;
        new_l2  = l2 + 1;
    }

    count = last_l - first_l + 1;
    lines = (wchar_t **)calloc((size_t)count, sizeof(wchar_t *));
    if (!lines) return;
    for (i = 0; i < count; i++) {
        lines[i] = editor_get_line_alloc(first_l + i);
        total_len += wcslen(lines[i]) + 2;
    }

    joined = (wchar_t *)malloc((total_len + 4) * sizeof(wchar_t));
    if (joined) {
        p = joined;
        if (dir < 0) {
            /* Move lines[1..count-1] before lines[0] */
            for (i = 1; i < count; i++) {
                size_t l = wcslen(lines[i]);
                memcpy(p, lines[i], l * sizeof(wchar_t)); p += l;
                *p++ = L'\r'; *p++ = L'\n';
            }
            {
                size_t l = wcslen(lines[0]);
                memcpy(p, lines[0], l * sizeof(wchar_t)); p += l;
            }
        } else {
            /* Move lines[count-1] before lines[0..count-2] */
            {
                size_t l = wcslen(lines[count - 1]);
                memcpy(p, lines[count - 1], l * sizeof(wchar_t)); p += l;
            }
            for (i = 0; i < count - 1; i++) {
                size_t l = wcslen(lines[i]);
                *p++ = L'\r'; *p++ = L'\n';
                memcpy(p, lines[i], l * sizeof(wchar_t)); p += l;
            }
        }
        *p = L'\0';

        sel_start = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)first_l, 0);
        last_idx  = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)last_l, 0);
        last_len  = (int)SendMessageW(g_app.h_editor, EM_LINELENGTH, (WPARAM)last_idx, 0);
        sel_end   = last_idx + last_len;

        SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)sel_start, (LPARAM)sel_end);
        SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)joined);

        {
            int ns = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)new_l1, 0);
            if (l1 == l2) {
                SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)ns, (LPARAM)ns);
            } else {
                int ne_i = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)new_l2, 0);
                int ne_l = (int)SendMessageW(g_app.h_editor, EM_LINELENGTH, (WPARAM)ne_i, 0);
                SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)ns, (LPARAM)(ne_i + ne_l));
            }
        }
        free(joined);
        SetFocus(g_app.h_editor);
        sync_live_preview_from_editor();
    }

    for (i = 0; i < count; i++) free(lines[i]);
    free(lines);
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

static const wchar_t *current_page_doc_name(void)
{
    if (!g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count)
        return g_app.store.pages[g_app.cur_page].filename;
    return NULL;
}

static int editor_try_paste_image(void)
{
    if (IsClipboardFormatAvailable(CF_BITMAP)) {
        if (OpenClipboard(g_app.hwnd)) {
            HBITMAP hbm = (HBITMAP)GetClipboardData(CF_BITMAP);
            wchar_t rel[MAX_PATH];
            int ok = 0;
            if (hbm && cs_store_save_dib_asset(&g_app.store, current_page_doc_name(), hbm, rel, MAX_PATH)) {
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
                if (cs_store_copy_asset_file(&g_app.store, current_page_doc_name(), fpath, rel, MAX_PATH))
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
        if (cs_store_copy_asset_file(&g_app.store, current_page_doc_name(), path, rel, MAX_PATH))
            insert_image_token_and_show(rel);
    }
}

static void do_attach_file_dialog(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"";
    if (g_app.on_home || g_app.cur_page < 0) return;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        wchar_t dst[MAX_PATH * 2];
        if (cs_store_copy_attachment(&g_app.store, current_page_doc_name(), path, dst, MAX_PATH * 2)) {
            layout_controls();
            InvalidateRect(g_app.hwnd, NULL, FALSE);
        }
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

/* -------------------------------------------------------------------------
 * Markdown / Cosense Table Editing Helpers (Insert, Format, Add Row/Col, TSV)
 * ------------------------------------------------------------------------- */
static int tbl_display_width(const wchar_t *s)
{
    int w = 0;
    while (s && *s) {
        w += (*s >= 0x1100) ? 2 : 1;
        s++;
    }
    return w;
}

static void tbl_insert_template(int rows, int cols)
{
    wchar_t buf[2048];
    size_t pos = 0;
    int r, c;
    if (!g_app.h_editor || g_app.on_home) return;
    if (g_app.fmt_syntax == 1) {
        pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"\r\ntable:%ls\r\n", TR(L"\u8868", L"Table"));
        for (r = 0; r < rows && pos < 1900; r++) {
            buf[pos++] = L'\t';
            for (c = 0; c < cols && pos < 1900; c++) {
                if (c > 0) buf[pos++] = L'\t';
                if (r == 0)
                    pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"%ls%d", TR(L"\u5217", L"Col"), c + 1);
                else
                    pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"-");
            }
            buf[pos++] = L'\r'; buf[pos++] = L'\n';
        }
    } else {
        pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"\r\n");
        for (c = 0; c < cols && pos < 1900; c++)
            pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"| %ls%d ", TR(L"\u5217", L"Col"), c + 1);
        pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"|\r\n");
        for (c = 0; c < cols && pos < 1900; c++)
            pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"| --- ");
        pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"|\r\n");
        for (r = 1; r < rows && pos < 1900; r++) {
            for (c = 0; c < cols && pos < 1900; c++)
                pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"|     ");
            pos += (size_t)_snwprintf(buf + pos, 2047 - pos, L"|\r\n");
        }
    }
    buf[pos] = L'\0';
    SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)buf);
    SetFocus(g_app.h_editor);
}

static void tbl_operate_current(int op) /* 0=format, 1=add_row, 2=add_col */
{
    wchar_t *txt;
    DWORD sel_s = 0, sel_e = 0;
    int cur_line, total_lines, first_l, last_l, r, c;
    int max_cols = 0, row_cnt = 0;
    wchar_t cells[64][16][128];
    int is_sep_row[64] = { 0 };
    int col_w[16] = { 0 };
    int start_off, end_off;
    wchar_t *out;
    size_t out_cap = 32768, oi = 0;

    if (!g_app.h_editor || g_app.on_home) return;
    txt = get_editor_text_alloc();
    if (!txt) return;

    SendMessageW(g_app.h_editor, EM_GETSEL, (WPARAM)&sel_s, (LPARAM)&sel_e);
    cur_line = (int)SendMessageW(g_app.h_editor, EM_LINEFROMCHAR, (WPARAM)sel_s, 0);
    total_lines = (int)SendMessageW(g_app.h_editor, EM_GETLINECOUNT, 0, 0);

    /* Find contiguous '|' lines around cur_line */
    first_l = last_l = cur_line;
    {
        wchar_t lbuf[1024];
        int li;
        /* Check current line */
        *(WORD *)lbuf = 1020;
        li = (int)SendMessageW(g_app.h_editor, EM_GETLINE, (WPARAM)cur_line, (LPARAM)lbuf);
        lbuf[li] = L'\0';
        {
            const wchar_t *p = lbuf;
            while (*p == L' ' || *p == L'\t') p++;
            if (*p != L'|') {
                free(txt);
                MessageBoxW(g_app.hwnd,
                            TR(L"\u30AB\u30FC\u30BD\u30EB\u3092 Markdown \u8868 (| ... |) \u306E\u884C\u306B\u7F6E\u3044\u3066\u304B\u3089\u5B9F\u884C\u3057\u3066\u304F\u3060\u3055\u3044\u3002",
                               L"Place the caret on a Markdown table (| ... |) line first."),
                            APP_TITLE, MB_OK | MB_ICONINFORMATION);
                return;
            }
        }
        while (first_l > 0) {
            const wchar_t *p;
            *(WORD *)lbuf = 1020;
            li = (int)SendMessageW(g_app.h_editor, EM_GETLINE, (WPARAM)(first_l - 1), (LPARAM)lbuf);
            lbuf[li] = L'\0';
            p = lbuf; while (*p == L' ' || *p == L'\t') p++;
            if (*p != L'|') break;
            first_l--;
        }
        while (last_l + 1 < total_lines) {
            const wchar_t *p;
            *(WORD *)lbuf = 1020;
            li = (int)SendMessageW(g_app.h_editor, EM_GETLINE, (WPARAM)(last_l + 1), (LPARAM)lbuf);
            lbuf[li] = L'\0';
            p = lbuf; while (*p == L' ' || *p == L'\t') p++;
            if (*p != L'|') break;
            last_l++;
        }
    }

    memset(cells, 0, sizeof(cells));
    for (r = first_l; r <= last_l && row_cnt < 62; r++) {
        wchar_t lbuf[1024];
        const wchar_t *s, *end;
        int li, col = 0, sep = 1;
        *(WORD *)lbuf = 1020;
        li = (int)SendMessageW(g_app.h_editor, EM_GETLINE, (WPARAM)r, (LPARAM)lbuf);
        while (li > 0 && (lbuf[li - 1] == L'\r' || lbuf[li - 1] == L'\n')) li--;
        lbuf[li] = L'\0';
        s = lbuf; end = lbuf + li;
        while (s < end && iswspace(*s)) s++;
        while (end > s && iswspace(end[-1])) end--;
        for (; s < end; s++) {
            if (*s != L'|' && *s != L'-' && *s != L':' && *s != L' ' && *s != L'\t') { sep = 0; break; }
        }
        is_sep_row[row_cnt] = sep;
        s = lbuf; end = lbuf + li;
        while (s < end && iswspace(*s)) s++;
        while (end > s && iswspace(end[-1])) end--;
        if (s < end && *s == L'|') s++;
        if (end > s && end[-1] == L'|') end--;
        while (s <= end && col < 15) {
            const wchar_t *bar = s, *a, *b;
            size_t clen;
            while (bar < end && *bar != L'|') bar++;
            a = s; b = bar;
            while (a < b && iswspace(*a)) a++;
            while (b > a && iswspace(b[-1])) b--;
            clen = (size_t)(b - a);
            if (clen >= 127) clen = 127;
            if (clen > 0) memcpy(cells[row_cnt][col], a, clen * sizeof(wchar_t));
            cells[row_cnt][col][clen] = L'\0';
            col++;
            if (bar >= end) break;
            s = bar + 1;
        }
        if (col > max_cols) max_cols = col;
        row_cnt++;
        if (op == 1 && r == cur_line && row_cnt < 62) {
            /* Insert blank row right below caret line */
            is_sep_row[row_cnt] = 0;
            row_cnt++;
        }
    }

    if (op == 2 && max_cols < 15) {
        if (row_cnt > 0) wcscpy(cells[0][max_cols], TR(L"\u65B0\u5217", L"Col"));
        if (row_cnt > 1 && is_sep_row[1]) wcscpy(cells[1][max_cols], L"---");
        max_cols++;
    }

    for (c = 0; c < max_cols; c++) {
        col_w[c] = 3;
        for (r = 0; r < row_cnt; r++) {
            if (!is_sep_row[r]) {
                int dw = tbl_display_width(cells[r][c]);
                if (dw > col_w[c]) col_w[c] = dw;
            }
        }
    }

    out = (wchar_t *)calloc(out_cap, sizeof(wchar_t));
    if (out) {
        for (r = 0; r < row_cnt && oi < out_cap - 256; r++) {
            if (r > 0) { out[oi++] = L'\r'; out[oi++] = L'\n'; }
            for (c = 0; c < max_cols && oi < out_cap - 160; c++) {
                out[oi++] = L'|'; out[oi++] = L' ';
                if (is_sep_row[r]) {
                    const wchar_t *cs = cells[r][c];
                    int lc = (cs[0] == L':');
                    int rc = (cs[0] && cs[wcslen(cs) - 1] == L':');
                    int k, w = col_w[c];
                    if (lc) { out[oi++] = L':'; w--; }
                    if (rc) w--;
                    if (w < 1) w = 1;
                    for (k = 0; k < w; k++) out[oi++] = L'-';
                    if (rc) out[oi++] = L':';
                } else {
                    int dw = tbl_display_width(cells[r][c]);
                    int pad = col_w[c] - dw;
                    size_t clen = wcslen(cells[r][c]);
                    memcpy(out + oi, cells[r][c], clen * sizeof(wchar_t));
                    oi += clen;
                    while (pad-- > 0) out[oi++] = L' ';
                }
                out[oi++] = L' ';
            }
            out[oi++] = L'|';
        }
        out[oi] = L'\0';

        start_off = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)first_l, 0);
        end_off   = (int)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)last_l, 0) +
                    (int)SendMessageW(g_app.h_editor, EM_LINELENGTH, (WPARAM)SendMessageW(g_app.h_editor, EM_LINEINDEX, (WPARAM)last_l, 0), 0);
        SendMessageW(g_app.h_editor, EM_SETSEL, (WPARAM)start_off, (LPARAM)end_off);
        SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)out);
        free(out);
    }
    free(txt);
    SetFocus(g_app.h_editor);
}

static void tbl_paste_tsv_from_clipboard(void)
{
    HANDLE hData;
    const wchar_t *clip;
    wchar_t *out;
    size_t out_cap = 32768, oi = 0;
    const wchar_t *p;
    int row = 0, cols = 0;

    if (!g_app.h_editor || g_app.on_home) return;
    if (!OpenClipboard(g_app.hwnd)) return;
    hData = GetClipboardData(CF_UNICODETEXT);
    if (!hData) { CloseClipboard(); return; }
    clip = (const wchar_t *)GlobalLock(hData);
    if (!clip) { CloseClipboard(); return; }

    out = (wchar_t *)calloc(out_cap, sizeof(wchar_t));
    if (out) {
        if (g_app.fmt_syntax == 1) {
            oi += (size_t)_snwprintf(out + oi, out_cap - oi - 1, L"\r\ntable:%ls\r\n", TR(L"\u8868", L"Table"));
            p = clip;
            while (*p && oi < out_cap - 256) {
                const wchar_t *eol = p;
                while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
                if (eol > p) {
                    size_t len = (size_t)(eol - p);
                    if (len > out_cap - oi - 8) len = out_cap - oi - 8;
                    out[oi++] = L'\t';
                    memcpy(out + oi, p, len * sizeof(wchar_t));
                    oi += len;
                    out[oi++] = L'\r'; out[oi++] = L'\n';
                }
                p = eol;
                if (*p == L'\r') p++;
                if (*p == L'\n') p++;
            }
        } else {
            out[oi++] = L'\r'; out[oi++] = L'\n';
            p = clip;
            while (*p && oi < out_cap - 512) {
                const wchar_t *eol = p;
                const wchar_t *q = p;
                int c = 0;
                while (*eol && *eol != L'\r' && *eol != L'\n') eol++;
                if (eol == p) {
                    p = eol;
                    if (*p == L'\r') p++;
                    if (*p == L'\n') p++;
                    continue;
                }
                while (q <= eol && oi < out_cap - 256) {
                    const wchar_t *tab = q;
                    size_t clen;
                    while (tab < eol && *tab != L'\t') tab++;
                    clen = (size_t)(tab - q);
                    if (clen > 120) clen = 120;
                    out[oi++] = L'|'; out[oi++] = L' ';
                    memcpy(out + oi, q, clen * sizeof(wchar_t));
                    oi += clen;
                    out[oi++] = L' ';
                    c++;
                    if (tab >= eol) break;
                    q = tab + 1;
                }
                out[oi++] = L'|'; out[oi++] = L'\r'; out[oi++] = L'\n';
                if (row == 0) {
                    int k;
                    cols = c;
                    for (k = 0; k < cols && oi < out_cap - 128; k++)
                        oi += (size_t)_snwprintf(out + oi, out_cap - oi - 1, L"| --- ");
                    out[oi++] = L'|'; out[oi++] = L'\r'; out[oi++] = L'\n';
                }
                row++;
                p = eol;
                if (*p == L'\r') p++;
                if (*p == L'\n') p++;
            }
        }
        out[oi] = L'\0';
        GlobalUnlock(hData);
        CloseClipboard();
        if (oi > 2) {
            SendMessageW(g_app.h_editor, EM_REPLACESEL, TRUE, (LPARAM)out);
            if (g_app.fmt_syntax == 0) tbl_operate_current(0);
        }
        free(out);
    } else {
        GlobalUnlock(hData);
        CloseClipboard();
    }
    SetFocus(g_app.h_editor);
}

static void show_fmt_table_menu(void)
{
    HMENU hm = CreatePopupMenu();
    RECT rc;
    int cmd;
    if (!hm) return;
    AppendMenuW(hm, MF_STRING, IDM_TBL_INS_2X3, TR(L"2\u5217 \u00D7 3\u884C \u306E\u8868\u3092\u633F\u5165", L"Insert 2x3 Table"));
    AppendMenuW(hm, MF_STRING, IDM_TBL_INS_3X3, TR(L"3\u5217 \u00D7 3\u884C \u306E\u8868\u3092\u633F\u5165", L"Insert 3x3 Table"));
    AppendMenuW(hm, MF_STRING, IDM_TBL_INS_4X4, TR(L"4\u5217 \u00D7 4\u884C \u306E\u8868\u3092\u633F\u5165", L"Insert 4x4 Table"));
    AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hm, MF_STRING, IDM_TBL_FORMAT,  TR(L"\u73FE\u5728\u306E\u8868\u3092\u81EA\u52D5\u6574\u5F62 (\u5217\u5E45\u63C3\u3048)", L"Auto-Format Current Table"));
    AppendMenuW(hm, MF_STRING, IDM_TBL_ADD_ROW, TR(L"\u73FE\u5728\u306E\u8868\u306B\u884C\u3092\u8FFD\u52A0", L"Add Row to Current Table"));
    AppendMenuW(hm, MF_STRING, IDM_TBL_ADD_COL, TR(L"\u73FE\u5728\u306E\u8868\u306B\u5217\u3092\u8FFD\u52A0", L"Add Column to Current Table"));
    AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hm, MF_STRING, IDM_TBL_PASTE_TSV, TR(L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9 (Excel/TSV) \u3092\u8868\u3068\u3057\u3066\u8CBC\u308A\u4ED8\u3051", L"Paste Clipboard (Excel/TSV) as Table"));

    if (g_app.h_fmt[22])
        GetWindowRect(g_app.h_fmt[22], &rc);
    else
        GetWindowRect(g_app.hwnd, &rc);

    SetForegroundWindow(g_app.hwnd);
    cmd = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, rc.left, rc.bottom + 1, 0, g_app.hwnd, NULL);
    PostMessageW(g_app.hwnd, WM_NULL, 0, 0);
    DestroyMenu(hm);

    if (cmd == IDM_TBL_INS_2X3)       tbl_insert_template(3, 2);
    else if (cmd == IDM_TBL_INS_3X3)  tbl_insert_template(3, 3);
    else if (cmd == IDM_TBL_INS_4X4)  tbl_insert_template(4, 4);
    else if (cmd == IDM_TBL_FORMAT)   tbl_operate_current(0);
    else if (cmd == IDM_TBL_ADD_ROW)  tbl_operate_current(1);
    else if (cmd == IDM_TBL_ADD_COL)  tbl_operate_current(2);
    else if (cmd == IDM_TBL_PASTE_TSV) tbl_paste_tsv_from_clipboard();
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
            /* If caret is inside a Markdown table row, Tab / Shift+Tab jumps between cells */
            {
                DWORD s = 0, e = 0;
                int line, lstart, llen;
                wchar_t lbuf[1024];
                SendMessageW(hwnd, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
                line = (int)SendMessageW(hwnd, EM_LINEFROMCHAR, (WPARAM)s, 0);
                lstart = (int)SendMessageW(hwnd, EM_LINEINDEX, (WPARAM)line, 0);
                *(WORD *)lbuf = 1020;
                llen = (int)SendMessageW(hwnd, EM_GETLINE, (WPARAM)line, (LPARAM)lbuf);
                lbuf[llen] = L'\0';
                {
                    const wchar_t *p = lbuf;
                    while (*p == L' ' || *p == L'\t') p++;
                    if (*p == L'|') {
                        int rel = (int)s - lstart;
                        int target = -1, k;
                        if (!shift) {
                            for (k = rel + 1; k < llen; k++) {
                                if (lbuf[k] == L'|') {
                                    int npos = k + 1;
                                    while (npos < llen && lbuf[npos] == L' ') npos++;
                                    if (npos < llen && lbuf[npos] != L'\r' && lbuf[npos] != L'\n')
                                        target = lstart + npos;
                                    break;
                                }
                            }
                        } else {
                            int seen = 0;
                            for (k = rel - 1; k >= 0; k--) {
                                if (lbuf[k] == L'|') {
                                    seen++;
                                    if (seen == 2) {
                                        int npos = k + 1;
                                        while (npos < llen && lbuf[npos] == L' ') npos++;
                                        target = lstart + npos;
                                        break;
                                    }
                                }
                            }
                        }
                        if (target >= 0) {
                            SendMessageW(hwnd, EM_SETSEL, (WPARAM)target, (LPARAM)target);
                            return 0;
                        }
                    }
                }
            }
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
        if (wParam == VK_ESCAPE && !g_app.ac_open && g_app.view_mode == VIEW_EDIT) {
            flush_current_page();
            g_app.view_mode = VIEW_READ;
            layout_controls();
            update_toolbar_labels();
            update_menu_checks();
            InvalidateRect(g_app.hwnd, NULL, FALSE);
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
        if ((GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000) && wParam == 'Z') {
            editor_do_redo();
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'Z') {
            editor_do_undo();
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'Y') {
            editor_do_redo();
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
        if ((GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000) && wParam == 'N') {
            create_new_page_external_prompt();
            return 0;
        }
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == 'N') {
            create_new_page_prompt();
            return 0;
        }
        if (wParam == VK_F1 || ((GetKeyState(VK_CONTROL) & 0x8000) && wParam == VK_OEM_2)) {
            show_cheatsheet_window();
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            show_home();
            return 0;
        }
        break;

    case WM_SYSKEYDOWN:
        if (wParam == VK_UP) {
            editor_move_line(-1);
            return 0;
        }
        if (wParam == VK_DOWN) {
            editor_move_line(1);
            return 0;
        }
        break;

    case WM_LBUTTONDBLCLK: {
        LRESULT r = CallWindowProcW(g_app.orig_editor_proc, hwnd, msg, wParam, lParam);
        wchar_t *txt = get_editor_text_alloc();
        if (txt) {
            DWORD s = 0, e = 0;
            wchar_t link[MAX_PATH * 2];
            SendMessageW(hwnd, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
            if (cs_extract_link_at(txt, (size_t)s, link, MAX_PATH * 2) && is_local_file_path_str(link)) {
                launch_local_file_path(link);
                free(txt);
                return 0;
            }
            free(txt);
        }
        return r;
    }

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
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
        if (wParam == VK_DOWN && ((GetKeyState(VK_MENU) & 0x8000) || GetWindowTextLengthW(hwnd) == 0)) {
            show_filter_history_menu();
            return 0;
        }
    }
    if (msg == WM_KEYDOWN) {
        if (wParam == VK_RETURN) {
            wchar_t q[CS_MAX_TITLE];
            GetWindowTextW(hwnd, q, CS_MAX_TITLE);
            if (q[0]) {
                KillTimer(g_app.hwnd, TIMER_FILTER_HIST);
                filter_hist_add(q);
                int exact = cs_store_find(&g_app.store, q);
                if (exact >= 0) open_page_by_index(exact, 1);
                else if (g_app.on_home && g_app.query_cnt == 1) open_page_by_index(g_app.query_idx[0], 1);
                else if (g_app.search_enter_create) open_page_by_title(q, 1);
                else if (!g_app.on_home) show_home();
                else if (g_app.query_cnt == 0 && g_app.h_status)
                    SendMessageW(g_app.h_status, SB_SETTEXTW, 0,
                                 (LPARAM)TR(L"\u8A72\u5F53\u3059\u308B\u30DA\u30FC\u30B8\u304C\u3042\u308A\u307E\u305B\u3093", L"No matching pages"));
            }
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            KillTimer(g_app.hwnd, TIMER_FILTER_HIST);
            SetWindowTextW(hwnd, L"");
            if (!g_app.on_home && g_app.view_mode != VIEW_READ)
                SetFocus(g_app.h_editor);
            else
                SetFocus(g_app.hwnd);
            return 0;
        }
    }
    if (msg == WM_KILLFOCUS) {
        if (g_app.query_text[0]) {
            KillTimer(g_app.hwnd, TIMER_FILTER_HIST);
            filter_hist_add(g_app.query_text);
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
    int x = 8, y = 8;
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
    MoveWindow(g_app.h_grep,     x, y, 28, 22, TRUE);   x += 34;

    /* Secondary tools moved into the unified Tools dropdown button */
    ShowWindow(g_app.h_filer,    SW_HIDE);
    ShowWindow(g_app.h_howm,     SW_HIDE);
    ShowWindow(g_app.h_clip_btn, SW_HIDE);
    ShowWindow(g_app.h_theme,    SW_HIDE);
    ShowWindow(g_app.h_help_btn, SW_HIDE);

    {
        int pad_w = 28;
        int set_w = 46;
        int tools_w = 56;
        int right_w = (g_app.on_home ? (98 + 31 + 31) : (31 + 31)) + (pad_w + 3) + (set_w + 3) + tools_w + 12;
        int srch_btns_w = 20 + 2 + 20 + 2;
        int srch_w = cw - x - right_w - srch_btns_w;
        if (srch_w < 70) srch_w = 70;
        MoveWindow(g_app.h_srch,      x, y, srch_w, 22, TRUE); x += srch_w + 2;
        MoveWindow(g_app.h_srch_clr,  x, y, 20,     22, TRUE); x += 22;
        MoveWindow(g_app.h_srch_hist, x, y, 20,     22, TRUE); x += 26;

        if (g_app.on_home) {
            ShowWindow(g_app.h_sort,     SW_SHOW);
            ShowWindow(g_app.h_list_btn, SW_SHOW);
            ShowWindow(g_app.h_cal_btn,  SW_SHOW);
            ShowWindow(g_app.h_view,     SW_HIDE);
            ShowWindow(g_app.h_pin,      SW_HIDE);
            MoveWindow(g_app.h_sort,     x, y, 94, 140, TRUE); x += 98;
            MoveWindow(g_app.h_list_btn, x, y, 28, 22, TRUE);  x += 31;
            MoveWindow(g_app.h_cal_btn,  x, y, 28, 22, TRUE);  x += 31;
        } else {
            ShowWindow(g_app.h_sort,     SW_HIDE);
            ShowWindow(g_app.h_list_btn, SW_HIDE);
            ShowWindow(g_app.h_cal_btn,  SW_HIDE);
            ShowWindow(g_app.h_view,     SW_SHOW);
            ShowWindow(g_app.h_pin,      SW_SHOW);
            MoveWindow(g_app.h_view,     x, y, 28, 22, TRUE);  x += 31;
            MoveWindow(g_app.h_pin,      x, y, 28, 22, TRUE);  x += 31;
        }
        ShowWindow(g_app.h_pad_btn, SW_SHOW);
        MoveWindow(g_app.h_pad_btn, x, y, pad_w, 22, TRUE); x += pad_w + 3;
        if (g_app.h_set_btn) {
            ShowWindow(g_app.h_set_btn, SW_SHOW);
            MoveWindow(g_app.h_set_btn, x, y, set_w, 22, TRUE); x += set_w + 3;
        }
        if (g_app.h_tools_btn) {
            ShowWindow(g_app.h_tools_btn, SW_SHOW);
            MoveWindow(g_app.h_tools_btn, x, y, tools_w, 22, TRUE);
        }
    }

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
        if (g_app.h_fmt_more)
            ShowWindow(g_app.h_fmt_more, SW_HIDE);
        for (i = 0; i < READ_BTN_COUNT; i++)
            ShowWindow(g_app.h_read_btn[i], SW_HIDE);
        if (g_app.home_howm_show && g_app.home_howm_cnt > 0 && ch > TOOLBAR_H + 140) {
            int bh = 26 + g_app.home_howm_cnt * 20 + 6;
            SetRect(&g_app.rc_home_howm, left_x, TOOLBAR_H, cw, TOOLBAR_H + bh);
            SetRect(&g_app.rc_grid, left_x, TOOLBAR_H + bh, cw, ch);
        } else {
            SetRectEmpty(&g_app.rc_home_howm);
            SetRect(&g_app.rc_grid, left_x, TOOLBAR_H, cw, ch);
        }
        SetRectEmpty(&g_app.rc_preview);
        SetRectEmpty(&g_app.rc_imgstrip);
        SetRectEmpty(&g_app.rc_attstrip);
        SetRectEmpty(&g_app.rc_minical);
        SetRectEmpty(&g_app.rc_hops);
    } else {
        int i, fx = left_x + 8;
        int top_y = TOOLBAR_H + FMTBAR_H;
        int use_rbar = (g_app.show_right_sidebar && (cw - left_x) >= 560) ? 1 : 0;
        int rbar_w = use_rbar ? 250 : 0;
        int main_r = cw - rbar_w;
        int main_w = main_r - left_x;
        int hops_h = 0;
        int body_h;
        if (use_rbar) {
            body_h = ch - top_y;
        } else {
            if (g_app.hops.group_cnt <= 1) {
                hops_h = (ch > 360) ? 112 : (ch / 4);
            } else {
                hops_h = (ch > 460) ? HOPS_PANEL_H : (ch * 42 / 100);
            }
            body_h = ch - top_y - hops_h;
        }
        int att_cnt = cs_store_list_attachments(&g_app.store, current_page_doc_name(), NULL, NULL, 1);
        int att_h = (att_cnt > 0 && body_h > 120) ? 30 : 0;
        static const int fwidths[FMT_BTN_COUNT] = { 56, 30, 30, 26, 26, 26, 26, 30, 34, 26, 44, 48, 42, 44, 68, 52, 24, 24, 42, 52, 24, 42, 44 };
        static const int rwidths[READ_BTN_COUNT] = { 134, 134, 54, 122, 52, 52, 26 };
        if (g_app.view_mode == VIEW_READ) {
            for (i = 0; i < FMT_BTN_COUNT; i++)
                ShowWindow(g_app.h_fmt[i], SW_HIDE);
            if (g_app.h_fmt_more)
                ShowWindow(g_app.h_fmt_more, SW_HIDE);
            for (i = 0; i < READ_BTN_COUNT; i++) {
                ShowWindow(g_app.h_read_btn[i], SW_SHOW);
                MoveWindow(g_app.h_read_btn[i], fx, TOOLBAR_H + 5, rwidths[i], 23, TRUE);
                fx += rwidths[i] + 5;
            }
        } else {
            static const int fmt_visible_order[] = {
                0, 1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 15, 22, 19
            };
            int k, nvis = (int)(sizeof(fmt_visible_order) / sizeof(fmt_visible_order[0]));
            for (i = 0; i < READ_BTN_COUNT; i++)
                ShowWindow(g_app.h_read_btn[i], SW_HIDE);
            for (i = 0; i < FMT_BTN_COUNT; i++)
                ShowWindow(g_app.h_fmt[i], SW_HIDE);
            for (k = 0; k < nvis; k++) {
                int idx = fmt_visible_order[k];
                ShowWindow(g_app.h_fmt[idx], SW_SHOW);
                MoveWindow(g_app.h_fmt[idx], fx, TOOLBAR_H + 5, fwidths[idx], 23, TRUE);
                fx += fwidths[idx] + 3;
            }
            if (g_app.h_fmt_more) {
                ShowWindow(g_app.h_fmt_more, SW_SHOW);
                MoveWindow(g_app.h_fmt_more, fx, TOOLBAR_H + 5, 58, 23, TRUE);
            }
        }
        if (body_h < 80) body_h = 80;
        SetRectEmpty(&g_app.rc_home_howm);
        SetRectEmpty(&g_app.rc_grid);
        SetRectEmpty(&g_app.rc_imgstrip);
        SetRectEmpty(&g_app.rc_attstrip);
        if (use_rbar) {
            int mcal_h = (ch - top_y > 320) ? 212 : ((ch - top_y) / 2);
            SetRect(&g_app.rc_minical, main_r, top_y, cw, top_y + mcal_h);
            SetRect(&g_app.rc_hops,    main_r, top_y + mcal_h, cw, ch);
        } else {
            SetRectEmpty(&g_app.rc_minical);
            SetRect(&g_app.rc_hops, left_x, top_y + body_h, cw, ch);
        }
        if (att_h > 0) {
            SetRect(&g_app.rc_attstrip, left_x, top_y + body_h - att_h, main_r, top_y + body_h);
            body_h -= att_h;
        }

        if (g_app.view_mode == VIEW_EDIT) {
            int img_cnt = cs_count_page_images(&g_app.store, g_app.live_text);
            int strip_h = (img_cnt > 0 && body_h > 220) ? 136 : 0;
            ShowWindow(g_app.h_editor, SW_SHOW);
            MoveWindow(g_app.h_editor, left_x, top_y, main_w, body_h - strip_h, TRUE);
            if (strip_h > 0)
                SetRect(&g_app.rc_imgstrip, left_x, top_y + body_h - strip_h, main_r, top_y + body_h);
            SetRectEmpty(&g_app.rc_preview);
        } else if (g_app.view_mode == VIEW_READ) {
            ShowWindow(g_app.h_editor, SW_HIDE);
            SetRect(&g_app.rc_preview, left_x, top_y, main_r, top_y + body_h);
        } else {
            int half = main_w / 2;
            ShowWindow(g_app.h_editor, SW_SHOW);
            MoveWindow(g_app.h_editor, left_x, top_y, half, body_h, TRUE);
            SetRect(&g_app.rc_preview, left_x + half + 1, top_y, main_r, top_y + body_h);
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
        if (!IsRectEmpty(&g_app.rc_home_howm)) {
            const CsTheme *th = &g_app.rctx.th;
            RECT r = g_app.rc_home_howm;
            HBRUSH bg = CreateSolidBrush(th->panel_bg);
            HPEN bp = CreatePen(PS_SOLID, 1, th->border);
            HGDIOBJ op;
            int y = r.top + 5, i;
            FillRect(hMem, &r, bg);
            DeleteObject(bg);
            op = SelectObject(hMem, bp);
            MoveToEx(hMem, r.left, r.bottom - 1, NULL);
            LineTo(hMem, r.right, r.bottom - 1);
            SelectObject(hMem, op);
            DeleteObject(bp);

            SetBkMode(hMem, TRANSPARENT);
            SelectObject(hMem, g_app.rctx.f_bold ? g_app.rctx.f_bold : g_app.hfont_ui);
            SetTextColor(hMem, th->text);
            {
                RECT hr = { r.left + 12, y, r.right - 230, y + 18 };
                DrawTextW(hMem, TR(L"\u4E88\u5B9A\u30FBTODO (howm \u6D6E\u304D\u6C88\u307F\u9806)", L"Schedules & TODO (howm)"), -1, &hr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }
            SelectObject(hMem, g_app.rctx.f_small ? g_app.rctx.f_small : g_app.hfont_ui);
            SetTextColor(hMem, th->link);
            SetRect(&g_app.home_howm_all_rc, r.right - 220, y, r.right - 122, y + 18);
            DrawTextW(hMem, TR(L"[\u4E00\u89A7\u3092\u958B\u304F]", L"[Open All]"), -1, &g_app.home_howm_all_rc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            SetTextColor(hMem, th->text_dim);
            SetRect(&g_app.home_howm_hide_rc, r.right - 116, y, r.right - 10, y + 18);
            DrawTextW(hMem, TR(L"[\u3053\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3067\u975E\u8868\u793A]", L"[Hide Here]"), -1, &g_app.home_howm_hide_rc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            y += 21;
            for (i = 0; i < g_app.home_howm_cnt && i < 5; i++) {
                const CsReminder *it = &g_app.home_howm_items[i];
                wchar_t dbuf[64], line[512];
                COLORREF kc = th->is_dark ? RGB(92, 204, 138) : RGB(36, 136, 78);
                RECT rr = { r.left + 12, y, r.right - 12, y + 19 };
                RECT kr = { rr.left, y + 1, rr.left + 54, y + 18 };
                RECT dr = { rr.left + 58, y + 1, rr.left + 210, y + 18 };
                RECT tr = { rr.left + 214, y + 1, rr.right - 144, y + 18 };
                RECT pr = { rr.right - 138, y + 1, rr.right, y + 18 };
                g_app.home_howm_item_rc[i] = rr;

                if (it->kind == L'!') kc = RGB(214, 58, 58);
                else if (it->kind == L'@') kc = th->link;
                else if (it->kind == L'-') kc = th->text_dim;
                else if (it->kind == L'~') kc = RGB(180, 128, 32);

                SelectObject(hMem, g_app.rctx.f_bold ? g_app.rctx.f_bold : g_app.hfont_ui);
                SetTextColor(hMem, kc);
                DrawTextW(hMem, howm_kind_label(it->kind), -1, &kr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                if (it->days_diff == 0)
                    _snwprintf(dbuf, 63, L"%04d-%02d-%02d (\u4ECA\u65E5)", it->year, it->month, it->day);
                else if (it->days_diff > 0)
                    _snwprintf(dbuf, 63, L"%04d-%02d-%02d (+%d\u65E5)", it->year, it->month, it->day, it->days_diff);
                else
                    _snwprintf(dbuf, 63, L"%04d-%02d-%02d (\u3042\u3068%d\u65E5)", it->year, it->month, it->day, -it->days_diff);
                dbuf[63] = L'\0';
                SelectObject(hMem, g_app.rctx.f_small ? g_app.rctx.f_small : g_app.hfont_ui);
                SetTextColor(hMem, th->text_dim);
                DrawTextW(hMem, dbuf, -1, &dr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                wcsncpy(line, it->text, 511);
                line[511] = L'\0';
                SelectObject(hMem, g_app.hfont_ui);
                SetTextColor(hMem, th->text);
                if (tr.right > tr.left + 20)
                    DrawTextW(hMem, line, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                if (it->page_idx >= 0 && it->page_idx < g_app.store.count && pr.right > pr.left + 20) {
                    SelectObject(hMem, g_app.rctx.f_small ? g_app.rctx.f_small : g_app.hfont_ui);
                    SetTextColor(hMem, th->link);
                    DrawTextW(hMem, g_app.store.pages[it->page_idx].title, -1, &pr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                }
                y += 20;
            }
        }
        int sav = SaveDC(hMem);
        IntersectClipRect(hMem, g_app.rc_grid.left, g_app.rc_grid.top, g_app.rc_grid.right, g_app.rc_grid.bottom);
        if (g_app.home_list_mode == 2) {
            calendar_ensure_ym();
            g_app.grid_content_h = cs_render_month_calendar(
                hMem, &g_app.rctx, &g_app.store,
                g_app.query_idx, g_app.query_cnt,
                &g_app.rc_grid, g_app.cal_year, g_app.cal_month,
                g_app.grid_hover_page, g_app.sort_mode, g_app.cal_schedule_only, &g_app.grid_hits);
        } else if (g_app.home_list_mode == 1) {
            g_app.grid_content_h = cs_render_title_list(
                hMem, &g_app.rctx, &g_app.store,
                g_app.query_idx, g_app.query_cnt,
                &g_app.rc_grid, g_app.grid_scroll, g_app.grid_hover_page, g_app.sort_mode, &g_app.grid_hits);
        } else {
            g_app.grid_content_h = cs_render_card_grid(
                hMem, &g_app.rctx, &g_app.store,
                g_app.query_idx, g_app.query_cnt,
                &g_app.rc_grid, g_app.grid_scroll, g_app.grid_hover_page, &g_app.grid_hits);
        }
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
        if (!IsRectEmpty(&g_app.rc_attstrip)) {
            int sav = SaveDC(hMem);
            IntersectClipRect(hMem, g_app.rc_attstrip.left, g_app.rc_attstrip.top,
                              g_app.rc_attstrip.right, g_app.rc_attstrip.bottom);
            cs_render_page_attachments(hMem, &g_app.rctx, &g_app.store,
                                       current_page_doc_name(),
                                       &g_app.rc_attstrip, &g_app.attstrip_hits);
            RestoreDC(hMem, sav);
        }
        if (!IsRectEmpty(&g_app.rc_minical)) {
            int sav = SaveDC(hMem);
            calendar_ensure_ym();
            IntersectClipRect(hMem, g_app.rc_minical.left, g_app.rc_minical.top,
                              g_app.rc_minical.right, g_app.rc_minical.bottom);
            cs_render_mini_calendar(
                hMem, &g_app.rctx, &g_app.store,
                g_app.query_idx, g_app.query_cnt,
                &g_app.rc_minical, g_app.cal_year, g_app.cal_month,
                g_app.sort_mode, &g_app.minical_hits);
            RestoreDC(hMem, sav);
        }
        if (!IsRectEmpty(&g_app.rc_hops)) {
            int sav = SaveDC(hMem);
            IntersectClipRect(hMem, g_app.rc_hops.left, g_app.rc_hops.top,
                              g_app.rc_hops.right, g_app.rc_hops.bottom);
            if (!IsRectEmpty(&g_app.rc_minical)) {
                g_app.hops_content_h = cs_render_hops_vertical(
                    hMem, &g_app.rctx, &g_app.store,
                    &g_app.hops, &g_app.rc_hops, g_app.hops_scroll,
                    g_app.hops_hover_hit, &g_app.hops_hits);
            } else {
                g_app.hops_content_h = cs_render_hops(
                    hMem, &g_app.rctx, &g_app.store,
                    &g_app.hops, &g_app.rc_hops, g_app.hops_scroll,
                    g_app.hops_hover_hit, &g_app.hops_hits);
            }
            /* Vertical scrollbar for 1-hop / 2-hop area when overflowing */
            {
                int vh = g_app.rc_hops.bottom - g_app.rc_hops.top;
                if (vh > 24 && g_app.hops_content_h > vh) {
                    int max_s = g_app.hops_content_h - vh;
                    int track_h = vh - 8;
                    int thumb_h = (int)((int64_t)track_h * vh / g_app.hops_content_h);
                    int thumb_y;
                    RECT r_tr, r_th;
                    HBRUSH btr, bth;
                    if (thumb_h < 28) thumb_h = 28;
                    if (thumb_h > track_h) thumb_h = track_h;
                    if (g_app.hops_scroll > max_s) g_app.hops_scroll = max_s;
                    thumb_y = g_app.rc_hops.top + 4 + (max_s > 0 ? (int)((int64_t)g_app.hops_scroll * (track_h - thumb_h) / max_s) : 0);
                    SetRect(&r_tr, g_app.rc_hops.right - 12, g_app.rc_hops.top + 4, g_app.rc_hops.right - 2, g_app.rc_hops.bottom - 4);
                    SetRect(&r_th, g_app.rc_hops.right - 11, thumb_y, g_app.rc_hops.right - 3, thumb_y + thumb_h);
                    btr = CreateSolidBrush(g_app.rctx.th.code_bg);
                    FillRect(hMem, &r_tr, btr);
                    DeleteObject(btr);
                    bth = CreateSolidBrush(g_app.hops_sb_drag ? g_app.rctx.th.link : g_app.rctx.th.text_dim);
                    FillRect(hMem, &r_th, bth);
                    DeleteObject(bth);
                }
            }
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
static void do_export_textpack_page(int page_idx)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2];
    const CsPage *p;
    size_t i;
    int acnt = 0;

    if (page_idx < 0 || page_idx >= g_app.store.count) return;
    flush_current_page();
    p = &g_app.store.pages[page_idx];
    _snwprintf(path, MAX_PATH * 2 - 1, L"%ls.textpack", p->title[0] ? p->title : L"note");
    path[MAX_PATH * 2 - 1] = L'\0';
    for (i = 0; path[i]; i++) {
        if (wcschr(L"\\/:*?\"<>|", path[i])) path[i] = L'_';
    }

    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"TextPack (*.textpack)\0*.textpack\0Markdown Zip (*.mdz)\0*.mdz\0All Files (*.*)\0*.*\0";
    ofn.lpstrDefExt = L"textpack";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&ofn)) {
        if (textpack_export_page(&g_app.store, page_idx, path, &acnt)) {
            wchar_t msg[192];
            _snwprintf(msg, 191,
                       L"TextPack \u3092\u66F8\u304D\u51FA\u3057\u307E\u3057\u305F\u3002\n(\u540C\u68B1\u753B\u50CF\u30FB\u6DFB\u4ED8: %d \u4EF6)", acnt);
            msg[191] = L'\0';
            MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(g_app.hwnd, L"TextPack \u306E\u66F8\u304D\u51FA\u3057\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
        }
    }
}

static void do_import_textpack_path(const wchar_t *path)
{
    int pidx = -1, acnt = 0;
    flush_current_page();
    if (textpack_import_file(&g_app.store, path, &pidx, &acnt) && pidx >= 0) {
        wchar_t msg[192];
        if (!g_app.store.is_vault)
            db_cache_record_save(&g_app.db, &g_app.store.pages[pidx], NULL);
        refresh_tree();
        open_page_by_index(pidx, 1);
        _snwprintf(msg, 191,
                   L"TextPack \u3092\u8AAD\u307F\u8FBC\u307F\u307E\u3057\u305F\u3002\n(\u753B\u50CF\u30FB\u6DFB\u4ED8: %d \u4EF6)", acnt);
        msg[191] = L'\0';
        MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBoxW(g_app.hwnd, L"TextPack \u306E\u8AAD\u307F\u8FBC\u307F\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
    }
}

static void do_import_textpack_dialog(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"";
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"TextPack / MDZ (*.textpack;*.mdz)\0*.textpack;*.mdz\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn))
        do_import_textpack_path(path);
}

static void show_image_context_menu(const wchar_t *full_img_path, int sx, int sy)
{
    HMENU hm;
    int cmd, in_store;
    if (!full_img_path || !full_img_path[0]) return;
    in_store = (!g_app.store.is_vault && cs_store_is_path_in_store(&g_app.store, full_img_path));
    hm = CreatePopupMenu();
    if (!hm) return;

    AppendMenuW(hm, MF_STRING, IDM_CTX_OPEN, L"\u5916\u90E8\u30D3\u30E5\u30FC\u30A2\u3067\u958B\u304F");
    AppendMenuW(hm, MF_STRING, IDM_CTX_EXPLORE, L"\u30A8\u30AF\u30B9\u30D7\u30ED\u30FC\u30E9\u3067\u8868\u793A");
    if (!g_app.on_home && g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count) {
        AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
        AppendMenuW(hm, MF_STRING, IDM_CTX_IMG_DEL_REF, L"\u30E1\u30E2\u304B\u3089\u524A\u9664 (Store\u306E\u30D5\u30A1\u30A4\u30EB\u306F\u6B8B\u3059)");
        if (in_store) {
            AppendMenuW(hm, MF_STRING, IDM_CTX_IMG_DEL_FILE, L"\u30E1\u30E2\u3068Store (\u5B9F\u30D5\u30A1\u30A4\u30EB) \u304B\u3089\u5B8C\u5168\u524A\u9664...");
        }
    }

    SetForegroundWindow(g_app.hwnd);
    cmd = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, sx, sy, 0, g_app.hwnd, NULL);
    PostMessageW(g_app.hwnd, WM_NULL, 0, 0);
    DestroyMenu(hm);

    if (cmd == IDM_CTX_OPEN) {
        open_image_in_external_viewer(full_img_path);
    } else if (cmd == IDM_CTX_EXPLORE) {
        wchar_t arg[MAX_PATH * 2 + 16];
        _snwprintf(arg, MAX_PATH * 2 + 15, L"/select,\"%ls\"", full_img_path);
        arg[MAX_PATH * 2 + 15] = L'\0';
        ShellExecuteW(g_app.hwnd, L"open", L"explorer.exe", arg, NULL, SW_SHOWNORMAL);
    } else if (cmd == IDM_CTX_IMG_DEL_REF || cmd == IDM_CTX_IMG_DEL_FILE) {
        int del_file = (cmd == IDM_CTX_IMG_DEL_FILE) ? 1 : 0;
        wchar_t *old_b = NULL;
        flush_current_page();
        if (del_file) {
            int other_refs = cs_store_count_image_refs(&g_app.store, full_img_path, g_app.cur_page);
            wchar_t q[MAX_PATH * 2 + 256];
            if (other_refs > 0) {
                _snwprintf(q, MAX_PATH * 2 + 255,
                           L"\u3053\u306E\u753B\u50CF\u306F\u4ED6\u306E %d \u4EF6\u306E\u30E1\u30E2\u304B\u3089\u3082\u53C2\u7167\u3055\u308C\u3066\u3044\u307E\u3059\u3002\n"
                           L"\u672C\u5F53\u306B Store (\u5B9F\u30D5\u30A1\u30A4\u30EB) \u304B\u3089\u5B8C\u5168\u524A\u9664\u3057\u307E\u3059\u304B\uFF1F\n\n%ls",
                           other_refs, full_img_path);
            } else {
                _snwprintf(q, MAX_PATH * 2 + 255,
                           L"\u3053\u306E\u753B\u50CF\u3092\u30E1\u30E2\u3068 Store (\u5B9F\u30D5\u30A1\u30A4\u30EB) \u304B\u3089\u5B8C\u5168\u524A\u9664\u3057\u307E\u3059\u304B\uFF1F\n\n%ls",
                           full_img_path);
            }
            q[MAX_PATH * 2 + 255] = L'\0';
            if (MessageBoxW(g_app.hwnd, q, APP_TITLE, MB_YESNO | MB_ICONWARNING) != IDYES)
                return;
        }
        if (g_app.cur_page >= 0 && g_app.cur_page < g_app.store.count) {
            old_b = g_app.store.pages[g_app.cur_page].body ? _wcsdup(g_app.store.pages[g_app.cur_page].body) : NULL;
            if (del_file) cs_render_clear_img_cache();
            cs_store_remove_image_from_page(&g_app.store, g_app.cur_page, full_img_path, del_file);
            if (!g_app.store.is_vault)
                db_cache_record_save(&g_app.db, &g_app.store.pages[g_app.cur_page], old_b);
            free(old_b);
            open_page_by_index(g_app.cur_page, 0);
        }
    }
}

static void do_clean_unused_images(void)
{
    int cnt = 0;
    wchar_t msg[256];
    if (g_app.store.is_vault) {
        MessageBoxW(g_app.hwnd, L"\u6697\u53F7\u5316\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3067\u306F\u3053\u306E\u6A5F\u80FD\u306F\u4F7F\u7528\u3067\u304D\u307E\u305B\u3093\u3002", APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }
    flush_current_page();
    cs_store_clean_unused_images(&g_app.store, 1, &cnt);
    if (cnt == 0) {
        MessageBoxW(g_app.hwnd, L"\u3069\u306E\u30E1\u30E2\u304B\u3089\u3082\u53C2\u7167\u3055\u308C\u3066\u3044\u306A\u3044\u672A\u4F7F\u7528\u753B\u50CF\u306F\u3042\u308A\u307E\u305B\u3093\u3067\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }
    _snwprintf(msg, 255,
               L"Store (image/ \u30FB _assets/) \u5185\u306B\u3001\u3069\u306E\u30E1\u30E2\u304B\u3089\u3082\u53C2\u7167\u3055\u308C\u3066\u3044\u306A\u3044\u753B\u50CF\u304C %d \u4EF6\u898B\u3064\u304B\u308A\u307E\u3057\u305F\u3002\n"
               L"\u3053\u308C\u3089\u306E\u753B\u50CF\u30D5\u30A1\u30A4\u30EB\u3092 Store \u304B\u3089\u4E00\u62EC\u524A\u9664\u3057\u307E\u3059\u304B\uFF1F", cnt);
    msg[255] = L'\0';
    if (MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_YESNO | MB_ICONWARNING) == IDYES) {
        int del_cnt = 0;
        cs_render_clear_img_cache();
        cs_store_clean_unused_images(&g_app.store, 0, &del_cnt);
        InvalidateRect(g_app.hwnd, NULL, FALSE);
        _snwprintf(msg, 255, L"%d \u4EF6\u306E\u672A\u4F7F\u7528\u753B\u50CF\u3092 Store \u304B\u3089\u524A\u9664\u3057\u307E\u3057\u305F\u3002", del_cnt);
        msg[255] = L'\0';
        MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
    }
}

static void do_reassign_dates_from_body(int ask_confirm)
{
    int upd = 0;
    wchar_t msg[256];
    if (ask_confirm) {
        if (MessageBoxW(g_app.hwnd,
                L"\u73FE\u5728\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u5185\u306E\u5168\u30E1\u30E2\u306B\u3064\u3044\u3066\u3001\u30BF\u30A4\u30C8\u30EB\u307E\u305F\u306F\u672C\u6587\u306B\u542B\u307E\u308C\u308B\u65E5\u4ED8\n"
                L"(YYYY-MM-DD / YYYY/MM/DD / YYYY\u5E74M\u6708D\u65E5 / frontmatter \u306E date: \u7B49)\n"
                L"\u304B\u3089\u4F5C\u6210\u65E5\u6642\u30FB\u66F4\u65B0\u65E5\u6642\u3092\u4E00\u62EC\u5272\u308A\u5F53\u3066\u3057\u76F4\u3057\u307E\u3059\u304B\uFF1F\n\n"
                L"\u203B\u65E5\u4ED8\u304C\u898B\u3064\u304B\u3089\u306A\u3044\u30E1\u30E2\u306E\u65E5\u6642\u306F\u5909\u66F4\u3055\u308C\u307E\u305B\u3093\u3002",
                APP_TITLE, MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
    }
    flush_current_page();
    SetCursor(LoadCursorW(NULL, IDC_WAIT));
    cs_store_reassign_dates_from_body(&g_app.store, &upd);
    if (!g_app.store.is_vault)
        db_cache_sync_store(&g_app.db, &g_app.store);
    refresh_query();
    refresh_tree();
    InvalidateRect(g_app.hwnd, NULL, FALSE);
    SetCursor(LoadCursorW(NULL, IDC_ARROW));
    _snwprintf(msg, 255, L"%d / %d \u4EF6\u306E\u30E1\u30E2\u306E\u65E5\u6642\u3092\u672C\u6587\u306E\u65E5\u4ED8\u306B\u5272\u308A\u5F53\u3066\u307E\u3057\u305F\u3002",
               upd, g_app.store.count);
    msg[255] = L'\0';
    MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
}

static void do_import_csv(void)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"";
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"CSV (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        int cnt = 0;
        flush_current_page();
        if (cs_store_import_vant_csv(&g_app.store, path, &cnt)) {
            wchar_t msg[128];
            db_cache_sync_store(&g_app.db, &g_app.store);
            _snwprintf(msg, 127, L"CSV \u304B\u3089 %d \u30DA\u30FC\u30B8\u3092\u8AAD\u307F\u8FBC\u307F\u307E\u3057\u305F\u3002", cnt);
            msg[127] = L'\0';
            MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
            if (MessageBoxW(g_app.hwnd,
                    L"\u672C\u6587\u306B\u3042\u308B\u65E5\u4ED8\u304B\u3089\u30E1\u30E2\u306E\u65E5\u6642\u3092\u4E00\u62EC\u5272\u308A\u5F53\u3066\u3057\u76F4\u3057\u307E\u3059\u304B\uFF1F\n(\u30AB\u30EC\u30F3\u30C0\u30FC\u8868\u793A\u306B\u5143\u306E\u65E5\u4ED8\u304C\u53CD\u6620\u3055\u308C\u307E\u3059)",
                    APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                do_reassign_dates_from_body(0);
            }
            refresh_tree();
            show_home();
        } else {
            MessageBoxW(g_app.hwnd,
                        L"CSV \u304B\u3089\u53D6\u308A\u8FBC\u3081\u308B\u30E1\u30E2\u304C\u898B\u3064\u304B\u308A\u307E\u305B\u3093\u3067\u3057\u305F\u3002",
                        APP_TITLE, MB_OK | MB_ICONWARNING);
        }
    }
}

static void format_unix_time_w(int64_t ts, wchar_t *out, size_t cap)
{
    if (ts <= 0) {
        wcsncpy(out, TR(L"\u4E0D\u660E", L"Unknown"), cap - 1);
        out[cap - 1] = L'\0';
        return;
    }
    {
        time_t t = (time_t)ts;
        struct tm *lt = localtime(&t);
        if (lt) {
            _snwprintf(out, cap - 1, L"%04d-%02d-%02d %02d:%02d:%02d",
                       lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday,
                       lt->tm_hour, lt->tm_min, lt->tm_sec);
            out[cap - 1] = L'\0';
        } else {
            wcsncpy(out, TR(L"\u4E0D\u660E", L"Unknown"), cap - 1);
            out[cap - 1] = L'\0';
        }
    }
}

static CsImportConflictAction on_json_import_conflict(
    const wchar_t *title,
    int64_t existing_updated,
    int64_t incoming_updated,
    void *user_data)
{
    HWND hwnd = (HWND)user_data;
    wchar_t t_pc[64], t_json[64];
    const wchar_t *cmp_msg;
    wchar_t msg[1024];
    UINT flags = MB_YESNOCANCEL | MB_ICONQUESTION;
    int res;

    format_unix_time_w(existing_updated, t_pc, 64);
    format_unix_time_w(incoming_updated, t_json, 64);

    if (existing_updated > 0 && incoming_updated > 0) {
        if (incoming_updated > existing_updated) {
            cmp_msg = TR(L"\u2192 JSON \u5074\u304C\u65B0\u3057\u3044\u3067\u3059",
                         L"-> JSON version is newer");
        } else if (existing_updated > incoming_updated) {
            cmp_msg = TR(L"\u2192 PC \u5074\u304C\u65B0\u3057\u3044\u3067\u3059\uFF08\u4E0A\u66F8\u304D\u3059\u308B\u3068\u53E4\u3044\u5185\u5BB9\u306B\u623B\u308A\u307E\u3059\uFF09",
                         L"-> PC version is newer (overwriting will revert changes)");
            flags |= MB_DEFBUTTON2;
        } else {
            cmp_msg = TR(L"\u2192 \u66F4\u65B0\u65E5\u6642\u306F\u540C\u3058\u3067\u3059",
                         L"-> Both have the same timestamp");
        }
    } else {
        cmp_msg = TR(L"\u2192 \u66F4\u65B0\u65E5\u6642\u3092\u6BD4\u8F03\u3067\u304D\u307E\u305B\u3093",
                     L"-> Cannot compare timestamps");
    }

    _snwprintf(msg, 1023,
        TR(L"\u540C\u3058\u30BF\u30A4\u30C8\u30EB\u306E\u30DA\u30FC\u30B8\u304C\u65E2\u306B\u5B58\u5728\u3057\u307E\u3059\u3002\u4E0A\u66F8\u304D\u3057\u307E\u3059\u304B\uFF1F\n\n"
           L"\u30DA\u30FC\u30B8: %ls\n"
           L"PC \u5074  : %ls\n"
           L"JSON \u5074: %ls\n"
           L"%ls\n\n"
           L"\u30FB\u306F\u3044: JSON \u5074\u3067\u4E0A\u66F8\u304D\u3059\u308B\n"
           L"\u30FB\u3044\u3044\u3048: \u30B9\u30AD\u30C3\u30D7\uFF08PC \u5074\u3092\u6B8B\u3059\uFF09\n"
           L"\u30FB\u30AD\u30E3\u30F3\u30BB\u30EB: \u8AAD\u307F\u8FBC\u307F\u3092\u4E2D\u6B62\u3059\u308B",
           L"A page with the same title already exists. Overwrite it?\n\n"
           L"Page: %ls\n"
           L"PC  : %ls\n"
           L"JSON: %ls\n"
           L"%ls\n\n"
           L"- Yes: Overwrite with JSON version\n"
           L"- No: Skip (keep PC version)\n"
           L"- Cancel: Abort import"),
        title ? title : L"", t_pc, t_json, cmp_msg);
    msg[1023] = L'\0';

    res = MessageBoxW(hwnd, msg, APP_TITLE, flags);
    if (res == IDYES) return CS_IMPORT_OVERWRITE;
    if (res == IDNO)  return CS_IMPORT_SKIP;
    return CS_IMPORT_CANCEL;
}

static void do_import_json_path(const wchar_t *path)
{
    int cnt = 0, skipped = 0;
    int conv_md = (MessageBoxW(g_app.hwnd,
        L"Cosense \u8A18\u6CD5\u3092 Markdown \u8A18\u6CD5\u306B\u5909\u63DB\u3057\u3066\u53D6\u308A\u8FBC\u307F\u307E\u3059\u304B\uFF1F\n\u30FB\u306F\u3044: Markdown \u3078\u5909\u63DB\uFF08Obsidian \u7B49\u3068\u4E92\u63DB\uFF09\n\u30FB\u3044\u3044\u3048: Cosense \u8A18\u6CD5\u306E\u307E\u307E\u53D6\u308A\u8FBC\u3080",
        APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) ? 1 : 0;
    flush_current_page();
    if (cs_store_import_cosense_json_ex(&g_app.store, path, &cnt, &skipped, conv_md,
                                        on_json_import_conflict, g_app.hwnd)) {
        wchar_t msg[192];
        db_cache_sync_store(&g_app.db, &g_app.store);
        if (skipped > 0) {
            _snwprintf(msg, 191,
                TR(L"%d \u30DA\u30FC\u30B8\u3092\u8AAD\u307F\u8FBC\u307F\u307E\u3057\u305F\uFF08\u30B9\u30AD\u30C3\u30D7: %d \u30DA\u30FC\u30B8\uFF09\u3002",
                   L"Imported %d page(s) (skipped: %d)."), cnt, skipped);
        } else {
            _snwprintf(msg, 191,
                TR(L"%d \u30DA\u30FC\u30B8\u3092\u8AAD\u307F\u8FBC\u307F\u307E\u3057\u305F\u3002",
                   L"Imported %d page(s)."), cnt);
        }
        msg[191] = L'\0';
        MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
        if (cnt > 0 && MessageBoxW(g_app.hwnd,
                L"\u672C\u6587\u306B\u3042\u308B\u65E5\u4ED8\u304B\u3089\u30E1\u30E2\u306E\u65E5\u6642\u3092\u4E00\u62EC\u5272\u308A\u5F53\u3066\u3057\u76F4\u3057\u307E\u3059\u304B\uFF1F\n(\u30AB\u30EC\u30F3\u30C0\u30FC\u8868\u793A\u306B\u5143\u306E\u65E5\u4ED8\u304C\u53CD\u6620\u3055\u308C\u307E\u3059)",
                APP_TITLE, MB_YESNO | MB_ICONQUESTION) == IDYES) {
            do_reassign_dates_from_body(0);
        }
        refresh_tree();
        show_home();
    } else {
        MessageBoxW(g_app.hwnd, L"JSON \u306E\u8AAD\u307F\u8FBC\u307F\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", APP_TITLE, MB_OK | MB_ICONWARNING);
    }
}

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
        do_import_json_path(path);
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

static void make_unique_import_project_dir(const wchar_t *base_name, wchar_t *out_dir, size_t cap)
{
    wchar_t exe_dir[MAX_PATH * 2], proj_root[MAX_PATH * 2], safe[96];
    size_t i, oi = 0;
    int suf = 2;

    get_exe_dir(exe_dir, MAX_PATH * 2);
    _snwprintf(proj_root, MAX_PATH * 2 - 1, L"%ls\\projects", exe_dir);
    proj_root[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(proj_root, NULL);

    for (i = 0; base_name && base_name[i] && oi < 80; i++) {
        wchar_t ch = base_name[i];
        if (wcschr(L"\\/:*?\"<>|", ch)) ch = L'_';
        safe[oi++] = ch;
    }
    while (oi > 0 && (safe[oi - 1] == L' ' || safe[oi - 1] == L'.')) oi--;
    safe[oi] = L'\0';
    if (!safe[0]) wcscpy(safe, L"imported");

    _snwprintf(out_dir, cap - 1, L"%ls\\%ls", proj_root, safe);
    out_dir[cap - 1] = L'\0';
    while (GetFileAttributesW(out_dir) != INVALID_FILE_ATTRIBUTES && suf < 100) {
        _snwprintf(out_dir, cap - 1, L"%ls\\%ls_%d", proj_root, safe, suf++);
        out_dir[cap - 1] = L'\0';
    }
    CreateDirectoryW(out_dir, NULL);
}

static void do_import_obsidian_vault(const wchar_t *preset_dir)
{
    wchar_t dir[MAX_PATH * 2];
    wchar_t vault_name[96];
    const wchar_t *bn, *bn2;
    int ans, total_pages = 0, total_assets = 0, proj_created = 0;
    wchar_t first_proj_dir[MAX_PATH * 2] = L"";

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
    normalize_dir_path(dir, dir, MAX_PATH * 2);

    bn = wcsrchr(dir, L'\\');
    bn2 = wcsrchr(dir, L'/');
    if (bn2 && (!bn || bn2 > bn)) bn = bn2;
    wcsncpy(vault_name, bn ? (bn + 1) : dir, 95);
    vault_name[95] = L'\0';
    if (!vault_name[0]) wcscpy(vault_name, L"Obsidian");

    ans = MessageBoxW(g_app.hwnd,
        L"Obsidian Vault \u306E\u53D6\u308A\u8FBC\u307F\u65B9\u6CD5\u3092\u9078\u3093\u3067\u304F\u3060\u3055\u3044:\n\n"
        L"\u30FB\u306F\u3044: \u30C8\u30C3\u30D7\u30D5\u30A9\u30EB\u30C0\u3054\u3068\u306B\u72EC\u7ACB\u3057\u305F\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u4F5C\u6210\n"
        L"  (Vault \u76F4\u4E0B\u306E\u30E1\u30E2\u306F Vault \u540D\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3001\u3055\u3089\u306B\u6DF1\u3044\u968E\u5C64\u306F\u30C4\u30EA\u30FC\u3067\u518D\u73FE)\n"
        L"\u30FB\u3044\u3044\u3048: 1\u3064\u306E\u65B0\u898F\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u306B\u307E\u3068\u3081\u3066\u53D6\u308A\u8FBC\u3080\n"
        L"  (\u5168\u30B5\u30D6\u30D5\u30A9\u30EB\u30C0\u3092\u5DE6\u30C4\u30EA\u30FC\u3067\u518D\u73FE\u30FB\u30D5\u30A9\u30EB\u30C0\u9593\u30EA\u30F3\u30AF\u30822\u30DB\u30C3\u30D7\u63A5\u7D9A)\n"
        L"\u30FB\u30AD\u30E3\u30F3\u30BB\u30EB: \u4E2D\u6B62",
        L"Obsidian Vault \u30A4\u30F3\u30DD\u30FC\u30C8", MB_YESNOCANCEL | MB_ICONQUESTION);
    if (ans == IDCANCEL) return;

    flush_current_page();
    SetCursor(LoadCursorW(NULL, IDC_WAIT));

    if (ans == IDYES) {
        /* Split by top-level subfolders into independent projects */
        wchar_t pat[MAX_PATH * 2];
        WIN32_FIND_DATAW fd;
        HANDLE hf;

        /* 1. Root-level .md files -> projects/<vault_name>/ */
        {
            wchar_t pdir[MAX_PATH * 2];
            CsStore tmp;
            int p = 0, a = 0;
            make_unique_import_project_dir(vault_name, pdir, MAX_PATH * 2);
            cs_store_init(&tmp, pdir);
            tmp.default_ext = CS_EXT_MD;
            if (cs_store_import_obsidian_vault_ex(&tmp, dir, dir, 1, &p, &a) && p > 0) {
                DbCache tdb;
                cs_store_reassign_dates_from_body(&tmp, NULL);
                memset(&tdb, 0, sizeof(tdb));
                if (db_cache_open(&tdb, pdir)) {
                    db_cache_sync_store(&tdb, &tmp);
                    db_cache_close(&tdb);
                }
                add_project_entry(pdir);
                if (!first_proj_dir[0]) wcscpy(first_proj_dir, pdir);
                total_pages += p;
                total_assets += a;
                proj_created++;
            } else {
                RemoveDirectoryW(pdir);
            }
            cs_store_free(&tmp);
        }

        /* 2. Each top-level subfolder -> projects/<subfolder>/ */
        _snwprintf(pat, MAX_PATH * 2 - 1, L"%ls\\*", dir);
        pat[MAX_PATH * 2 - 1] = L'\0';
        hf = FindFirstFileW(pat, &fd);
        if (hf != INVALID_HANDLE_VALUE) {
            do {
                if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
                    fd.cFileName[0] != L'.' &&
                    _wcsicmp(fd.cFileName, L"_assets") != 0 &&
                    _wcsicmp(fd.cFileName, L"image") != 0 &&
                    _wcsicmp(fd.cFileName, L"assets") != 0) {
                    wchar_t sub_src[MAX_PATH * 2], pdir[MAX_PATH * 2];
                    CsStore tmp;
                    int p = 0, a = 0;
                    _snwprintf(sub_src, MAX_PATH * 2 - 1, L"%ls\\%ls", dir, fd.cFileName);
                    sub_src[MAX_PATH * 2 - 1] = L'\0';
                    make_unique_import_project_dir(fd.cFileName, pdir, MAX_PATH * 2);
                    cs_store_init(&tmp, pdir);
                    tmp.default_ext = CS_EXT_MD;
                    if (cs_store_import_obsidian_vault_ex(&tmp, dir, sub_src, 0, &p, &a) && p > 0) {
                        DbCache tdb;
                        cs_store_reassign_dates_from_body(&tmp, NULL);
                        memset(&tdb, 0, sizeof(tdb));
                        if (db_cache_open(&tdb, pdir)) {
                            db_cache_sync_store(&tdb, &tmp);
                            db_cache_close(&tdb);
                        }
                        add_project_entry(pdir);
                        if (!first_proj_dir[0]) wcscpy(first_proj_dir, pdir);
                        total_pages += p;
                        total_assets += a;
                        proj_created++;
                    } else {
                        RemoveDirectoryW(pdir);
                    }
                    cs_store_free(&tmp);
                }
            } while (FindNextFileW(hf, &fd));
            FindClose(hf);
        }
    } else {
        /* Single new project with '/' folder hierarchy preserved */
        wchar_t pdir[MAX_PATH * 2];
        CsStore tmp;
        int p = 0, a = 0;
        make_unique_import_project_dir(vault_name, pdir, MAX_PATH * 2);
        cs_store_init(&tmp, pdir);
        tmp.default_ext = CS_EXT_MD;
        if (cs_store_import_obsidian_vault_ex(&tmp, dir, NULL, 0, &p, &a) && p > 0) {
            DbCache tdb;
            cs_store_reassign_dates_from_body(&tmp, NULL);
            memset(&tdb, 0, sizeof(tdb));
            if (db_cache_open(&tdb, pdir)) {
                db_cache_sync_store(&tdb, &tmp);
                db_cache_close(&tdb);
            }
            add_project_entry(pdir);
            wcscpy(first_proj_dir, pdir);
            total_pages = p;
            total_assets = a;
            proj_created = 1;
        } else {
            RemoveDirectoryW(pdir);
        }
        cs_store_free(&tmp);
    }

    if (total_pages > 0 && first_proj_dir[0]) {
        wchar_t msg[256];
        save_ini();
        refresh_project_combo();
        switch_project(first_proj_dir);
        _snwprintf(msg, 255,
                   L"Obsidian Vault \u304B\u3089 %d \u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u306B %d \u30DA\u30FC\u30B8\uFF08\u753B\u50CF %d \u4EF6\uFF09\u3092\u30A4\u30F3\u30DD\u30FC\u30C8\u3057\u307E\u3057\u305F\u3002",
                   proj_created, total_pages, total_assets);
        msg[255] = L'\0';
        MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBoxW(g_app.hwnd,
                    L"\u6307\u5B9A\u3055\u308C\u305F\u30D5\u30A9\u30EB\u30C0\u306B .md \u30D5\u30A1\u30A4\u30EB\u304C\u898B\u3064\u304B\u308A\u307E\u305B\u3093\u3067\u3057\u305F\u3002",
                    APP_TITLE, MB_OK | MB_ICONWARNING);
    }
}

static void ensure_help_project(void)
{
    wchar_t exe_dir[MAX_PATH * 2], proj_root[MAX_PATH * 2], help_dir[MAX_PATH * 2], sub[MAX_PATH * 2];
    CsStore hs;
    get_exe_dir(exe_dir, MAX_PATH * 2);
    _snwprintf(proj_root, MAX_PATH * 2 - 1, L"%ls\\projects", exe_dir);
    proj_root[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(proj_root, NULL);

    /* Ensure standard workspace projects: draft (inbox), memo (organized), ai (AI sandbox) */
    _snwprintf(sub, MAX_PATH * 2 - 1, L"%ls\\draft", proj_root); sub[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(sub, NULL);
    _snwprintf(sub, MAX_PATH * 2 - 1, L"%ls\\memo", proj_root); sub[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(sub, NULL);
    _snwprintf(sub, MAX_PATH * 2 - 1, L"%ls\\ai", proj_root); sub[MAX_PATH * 2 - 1] = L'\0';
    CreateDirectoryW(sub, NULL);

    _snwprintf(help_dir, MAX_PATH * 2 - 1, L"%ls\\help", proj_root);
    help_dir[MAX_PATH * 2 - 1] = L'\0';

    cs_store_init(&hs, help_dir);
    hs.default_ext = CS_EXT_MD;
    cs_store_reload(&hs);
    if (hs.count == 0) {
        cs_store_create_or_open(&hs, L"\u306F\u3058\u3081\u306B",
            L"## HopNote \u3078\u3088\u3046\u3053\u305D\r\n"
            L"- Win32 \u30CD\u30A4\u30C6\u30A3\u30D6\u3067\u52D5\u304F\u8EFD\u91CF\u30ED\u30FC\u30AB\u30EB\u30E1\u30E2\u74B0\u5883\u3067\u3059\u3002\r\n"
            L"- \u5DE6\u4E0A\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u5207\u66FF\u304B\u3089 `notes` (\u81EA\u5206\u306E\u30E1\u30E2) \u3068 `help` (\u3053\u306E\u30AC\u30A4\u30C9) \u3092\u884C\u304D\u6765\u3067\u304D\u307E\u3059\u3002\r\n"
            L"- [[Markdown\u3068Cosense\u8A18\u6CD5]] \u3084 [[2\u30DB\u30C3\u30D7\u30EA\u30F3\u30AF]] \u3084 [[\u4E88\u5B9A\u30FBTODO (howm)]] \u3092\u30AF\u30EA\u30C3\u30AF\u3057\u3066\u8A66\u3057\u3066\u307F\u3066\u304F\u3060\u3055\u3044\u3002\r\n"
            L"- \u3044\u3064\u3067\u3082 `F1` \u307E\u305F\u306F\u66F8\u5F0F\u30D0\u30FC\u306E `?` \u30DC\u30BF\u30F3\u3067\u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8\u3092\u96A3\u306B\u51FA\u305B\u307E\u3059\u3002\r\n"
            L"\r\n"
            L"#\u30AC\u30A4\u30C9 #HopNote");
        cs_store_create_or_open(&hs, L"Markdown\u3068Cosense\u8A18\u6CD5",
            L"## \u4E21\u65B9\u306E\u8A18\u6CD5\u30921\u30DA\u30FC\u30B8\u3067\u6DF7\u5728\u3067\u304D\u307E\u3059\r\n"
            L"- \u30EA\u30F3\u30AF: `[[\u30EA\u30F3\u30AF]]` / `[\u30EA\u30F3\u30AF]` / `#\u30BF\u30B0` (`[` \u5165\u529B\u3067\u88DC\u5B8C)\r\n"
            L"- \u898B\u51FA\u3057\u30FB\u88C5\u98FE: `#` `##` `**\u592A\u5B57**` `~~\u6253\u6D88~~` `` `\u30B3\u30FC\u30C9` `` / `[*** \u5927]` `[** \u4E2D]` `[* \u592A\u5B57]` `[/ \u659C\u4F53]` `[- \u6253\u6D88]` `[_ \u4E0B\u7DDA]`\r\n"
            L"- \u7B87\u6761\u66F8\u304D: `- ` / `- [ ] ` / \u884C\u982D\u30B9\u30DA\u30FC\u30B9 (`Tab` / `Shift+Tab`)\r\n"
            L"- \u753B\u50CF: `Ctrl+V` \u307E\u305F\u306F\u30C9\u30E9\u30C3\u30B0\uFF06\u30C9\u30ED\u30C3\u30D7\u3067 `image/<\u30C9\u30AD\u30E5\u30E1\u30F3\u30C8\u540D>/` \u3078\u4FDD\u5B58\r\n"
            L"\r\n"
            L"#\u30AC\u30A4\u30C9");
        cs_store_create_or_open(&hs, L"2\u30DB\u30C3\u30D7\u30EA\u30F3\u30AF",
            L"- \u540C\u3058 [[\u30EA\u30F3\u30AF]] \u3084 #\u30BF\u30B0 \u3092\u5171\u6709\u3059\u308B\u30DA\u30FC\u30B8\u304C\u4E0B\u90E8\u306B\u81EA\u52D5\u8868\u793A\u3055\u308C\u307E\u3059\u3002\r\n"
            L"- \u3053\u306E\u30DA\u30FC\u30B8\u306F #\u30AC\u30A4\u30C9 \u3092\u6301\u3063\u3066\u3044\u308B\u305F\u3081\u3001[[\u306F\u3058\u3081\u306B]] \u3084 [[Markdown\u3068Cosense\u8A18\u6CD5]] \u3068 2-hop \u3067\u7E4B\u304C\u308A\u307E\u3059\u3002\r\n"
            L"\r\n"
            L"#\u30AC\u30A4\u30C9 #HopNote");
        cs_store_create_or_open(&hs, L"\u4E88\u5B9A\u30FBTODO (howm)",
            L"## \u30E1\u30E2\u306E\u4E2D\u306B\u66F8\u304D\u3063\u3071\u306A\u3057\u3067\u81EA\u52D5\u56DE\u53CE\r\n"
            L"- \u66F8\u5F0F\u30D0\u30FC\u306E\u300C\u4E88\u5B9A\u25BE\u300D\u30DC\u30BF\u30F3\u304B\u3089\u30EF\u30F3\u30AF\u30EA\u30C3\u30AF\u3067\u633F\u5165\u3067\u304D\u307E\u3059\u3002\r\n"
            L"- `[YYYY-MM-DD]! \u7DE0\u5207` / `@ \u4E88\u5B9A` / `+ TODO` / `- \u899A\u66F8` / `~ \u4FDD\u7559` / `. \u5B8C\u4E86`\r\n"
            L"- \u30C4\u30FC\u30EB\u30D0\u30FC\u306E\u4E88\u5B9A\u30A2\u30A4\u30B3\u30F3 (`Ctrl+Shift+T`) \u3067\u5168\u30E1\u30E2\u304B\u3089\u512A\u5148\u5EA6\u9806\u306B\u4E00\u89A7\u8868\u793A\u3055\u308C\u3001`Space` \u3067\u5B8C\u4E86\u306B\u3067\u304D\u307E\u3059\u3002\r\n"
            L"\r\n"
            L"#\u30AC\u30A4\u30C9 #TODO");
        cs_store_toggle_pin(&hs, 0);
    }
    if (cs_store_find(&hs, L"\u30A2\u30A6\u30C8\u30E9\u30A4\u30F3\u7DE8\u96C6\u306E\u30B3\u30C4") < 0) {
        cs_store_create_or_open(&hs, L"\u30A2\u30A6\u30C8\u30E9\u30A4\u30F3\u7DE8\u96C6\u306E\u30B3\u30C4",
            L"## HopNote \u3092\u30A2\u30A6\u30C8\u30E9\u30A4\u30F3\u30D7\u30ED\u30BB\u30C3\u30B5\u3068\u3057\u3066\u4F7F\u3046\r\n"
            L"### 1. \u5DE6\u30C4\u30EA\u30FC\u3067\u968E\u5C64\u7BA1\u7406 (Story Editor / Nami2000 \u98A8)\r\n"
            L"- \u30DA\u30FC\u30B8\u30BF\u30A4\u30C8\u30EB\u3092 `/` \u533A\u5207\u308A\u306B\u3059\u308B\u3068\u3001\u5DE6\u30C4\u30EA\u30FC\u306E\u300C\u3059\u3079\u3066\u300D\u304C\u81EA\u52D5\u3067\u968E\u5C64\u5316\u3055\u308C\u307E\u3059\u3002\r\n"
            L"  - \u4F8B: `\u4F01\u753B/\u7B2C1\u7AE0/\u5C0E\u5165`\u3001`\u4F01\u753B/\u7B2C1\u7AE0/\u8AB2\u984C`\u3001`\u4F01\u753B/\u7B2C2\u7AE0/\u89E3\u6C7A\u7B56`\r\n"
            L"- \u30C4\u30EA\u30FC\u4E0A\u3067 `\u2191` / `\u2193` \u30AD\u30FC\u3092\u62BC\u3059\u3060\u3051\u3067\u53F3\u30DA\u30A4\u30F3\u306E\u672C\u6587\u304C\u5373\u5EA7\u306B\u5207\u308A\u66FF\u308F\u308A\u307E\u3059\u3002\r\n"
            L"- \u968E\u5C64\u3092\u307E\u305F\u3044\u3067 `[[\u30EA\u30F3\u30AF]]` \u3084 `#\u30BF\u30B0` \u3092\u8CBC\u308C\u3070\u3001[[2\u30DB\u30C3\u30D7\u30EA\u30F3\u30AF]] \u3067\u6A2A\u306E\u7E4B\u304C\u308A\u3082\u81EA\u52D5\u3067\u898B\u3048\u307E\u3059\u3002\r\n"
            L"\r\n"
            L"### 2. 1\u30DA\u30FC\u30B8\u5185\u3067\u30A4\u30F3\u30C7\u30F3\u30C8\u30A2\u30A6\u30C8\u30E9\u30A4\u30F3 (Cosense / WorkFlowy \u98A8)\r\n"
            L"- `Tab` / `Shift+Tab` \u3067\u7B87\u6761\u66F8\u304D\u306E\u6BB5\u4E0B\u3052\u30FB\u6BB5\u4E0A\u3052\u304C\u3067\u304D\u307E\u3059\u3002\r\n"
            L"- **`Alt+\u2191` / `Alt+\u2193`**\uFF08\u307E\u305F\u306F\u66F8\u5F0F\u30D0\u30FC\u306E `\u2191` / `\u2193` \u30DC\u30BF\u30F3\uFF09\u3067\u3001\u73FE\u5728\u884C\u3084\u9078\u629E\u3057\u305F\u8907\u6570\u884C\u30D6\u30ED\u30C3\u30AF\u3092\u305D\u306E\u307E\u307E\u4E0A\u4E0B\u306B\u5165\u308C\u66FF\u3048\u3089\u308C\u307E\u3059\u3002\r\n"
            L"- \u53F3\u30AF\u30EA\u30C3\u30AF\u306E\u300C\u3053\u306E\u30DA\u30FC\u30B8\u3092\u8907\u88FD...\u300D\u3092\u4F7F\u3046\u3068\u3001\u7AE0\u30C6\u30F3\u30D7\u30EC\u30FC\u30C8\u3084\u65E5\u5831\u306E\u91CF\u7523\u3082\u7C21\u5358\u3067\u3059\u3002\r\n"
            L"\r\n"
            L"#\u30AC\u30A4\u30C9 #HopNote");
    }
    cs_store_free(&hs);
}

/* -------------------------------------------------------------------------
 * Main Window Procedure
 * ------------------------------------------------------------------------- */
static void apply_ui_language(void);

static void show_ext_status_dialog(HWND owner)
{
    SendMessageW(g_app.hwnd, WM_COMMAND, IDM_EXT_STATUS, 0);
    (void)owner;
}

static void open_settings_dialog(HWND hwnd)
{
    HopNoteSettings cfg;
    const wchar_t *tnames[CS_THEME_COUNT];
    int i, lang_changed, ext_changed;

    memset(&cfg, 0, sizeof(cfg));
    cfg.ui_lang             = g_app.ui_lang;
    cfg.default_ext         = g_app.store.default_ext;
    cfg.theme_id            = g_app.theme_id;
    cfg.bevel_style         = g_app.bevel_style;
    cfg.search_enter_create = g_app.search_enter_create;
    cfg.tray_minimize       = g_app.tray_minimize;
    cfg.show_tree           = g_app.show_tree;
    cfg.show_right_sidebar  = g_app.show_right_sidebar;
    wcsncpy(cfg.ext_editor, g_app.ext_editor, MAX_PATH * 2 - 1);
    wcsncpy(cfg.ext_filer,  g_app.ext_filer,  MAX_PATH * 2 - 1);
    wcsncpy(cfg.ext_viewer, g_app.ext_viewer, MAX_PATH * 2 - 1);
    wcsncpy(cfg.susie_dir,  g_app.susie_dir,  MAX_PATH * 2 - 1);
    wcsncpy(cfg.dll_dir,    g_app.dll_dir,    MAX_PATH * 2 - 1);
    wcsncpy(cfg.hk_scrap,   g_app.hk_scrap,   31);
    wcsncpy(cfg.hk_pad,     g_app.hk_pad,     31);
    wcsncpy(cfg.hk_help,    g_app.hk_help,    31);
    wcsncpy(cfg.hk_snip,    g_app.hk_snip,    31);

    for (i = 0; i < CS_THEME_COUNT; i++)
        tnames[i] = cs_theme_name(i);

    if (!hopnote_show_settings_dialog(hwnd, &cfg, tnames, CS_THEME_COUNT, show_ext_status_dialog))
        return;

    lang_changed = (cfg.ui_lang != g_app.ui_lang);
    ext_changed = (_wcsicmp(cfg.susie_dir, g_app.susie_dir) != 0 ||
                   _wcsicmp(cfg.dll_dir, g_app.dll_dir) != 0);

    g_app.ui_lang             = cfg.ui_lang;
    g_app.store.default_ext   = cfg.default_ext;
    g_app.theme_id            = cfg.theme_id;
    g_app.bevel_style         = cfg.bevel_style;
    g_app.search_enter_create = cfg.search_enter_create;
    g_app.tray_minimize       = cfg.tray_minimize;
    g_app.show_tree           = cfg.show_tree;
    g_app.show_right_sidebar  = cfg.show_right_sidebar;
    wcsncpy(g_app.ext_editor, cfg.ext_editor, MAX_PATH * 2 - 1); g_app.ext_editor[MAX_PATH * 2 - 1] = L'\0';
    wcsncpy(g_app.ext_filer,  cfg.ext_filer,  MAX_PATH * 2 - 1); g_app.ext_filer[MAX_PATH * 2 - 1]  = L'\0';
    wcsncpy(g_app.ext_viewer, cfg.ext_viewer, MAX_PATH * 2 - 1); g_app.ext_viewer[MAX_PATH * 2 - 1] = L'\0';
    wcsncpy(g_app.susie_dir,  cfg.susie_dir,  MAX_PATH * 2 - 1); g_app.susie_dir[MAX_PATH * 2 - 1]  = L'\0';
    wcsncpy(g_app.dll_dir,    cfg.dll_dir,    MAX_PATH * 2 - 1); g_app.dll_dir[MAX_PATH * 2 - 1]    = L'\0';
    wcsncpy(g_app.hk_scrap,   cfg.hk_scrap,   31); g_app.hk_scrap[31] = L'\0';
    wcsncpy(g_app.hk_pad,     cfg.hk_pad,     31); g_app.hk_pad[31]   = L'\0';
    wcsncpy(g_app.hk_help,    cfg.hk_help,    31); g_app.hk_help[31]  = L'\0';
    wcsncpy(g_app.hk_snip,    cfg.hk_snip,    31); g_app.hk_snip[31]  = L'\0';

    cs_render_set_theme(&g_app.rctx, g_app.theme_id);
    g_app.dark_mode = g_app.rctx.dark_mode;
    update_theme_brushes();

    if (ext_changed) {
        wchar_t exe_dir[MAX_PATH * 2];
        get_exe_dir(exe_dir, MAX_PATH * 2);
        susie_init(exe_dir, g_app.susie_dir);
        ext_search_init(exe_dir, g_app.dll_dir);
    }

    register_all_hotkeys(hwnd);
    save_ini();
    if (lang_changed)
        apply_ui_language();
    layout_controls();
    update_toolbar_labels();
    InvalidateRect(hwnd, NULL, TRUE);
}

static HMENU create_main_menubar(void)
{
    HMENU hBar   = CreateMenu();
    HMENU hFile  = CreatePopupMenu();
    HMENU hImp   = CreatePopupMenu();
    HMENU hExp   = CreatePopupMenu();
    HMENU hEdit  = CreatePopupMenu();
    HMENU hView  = CreatePopupMenu();
    HMENU hHomeV = CreatePopupMenu();
    HMENU hPageV = CreatePopupMenu();
    HMENU hTheme = CreatePopupMenu();
    HMENU hProj  = CreatePopupMenu();
    HMENU hDb    = CreatePopupMenu();
    HMENU hMaint = CreatePopupMenu();
    HMENU hSet   = CreatePopupMenu();
    HMENU hHelp  = CreatePopupMenu();

    /* File */
    AppendMenuW(hFile, MF_STRING, IDM_NEW_PAGE,       TR(L"\u65B0\u898F\u30DA\u30FC\u30B8(&N)\tCtrl+N", L"New Page(&N)\tCtrl+N"));
    AppendMenuW(hFile, MF_STRING, IDM_NEW_EXT_ED,     TR(L"\u65B0\u898F\u30DA\u30FC\u30B8\u3092\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u4F5C\u6210(&W)...\tCtrl+Shift+N", L"New Page in External Editor(&W)...\tCtrl+Shift+N"));
    AppendMenuW(hFile, MF_STRING, IDM_CLIP_SCRAP,     TR(L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u304B\u3089\u65B0\u898F\u30E1\u30E2(&C)\tCtrl+Alt+V", L"New Note from Clipboard(&C)\tCtrl+Alt+V"));
    AppendMenuW(hFile, MF_STRING, IDM_CLIP_WATCH,     TR(L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u81EA\u52D5\u76E3\u8996", L"Auto-Watch Clipboard"));
    AppendMenuW(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hFile, MF_STRING, IDM_OPEN_EXT_ED,    TR(L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F(&E)\tCtrl+E", L"Open in External Editor(&E)\tCtrl+E"));
    AppendMenuW(hFile, MF_STRING, IDM_DUPLICATE_PAGE, TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u8907\u88FD(&U)...", L"Duplicate Page(&U)..."));
    AppendMenuW(hFile, MF_STRING, IDM_MOVE_TO_PROJ,   TR(L"\u5225\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3078\u79FB\u52D5(&M)...", L"Move to Another Project(&M)..."));
    AppendMenuW(hFile, MF_STRING, IDM_ATTACH_FILE,    TR(L"\u30D5\u30A1\u30A4\u30EB\u3092\u6DFB\u4ED8 (assets/)(&A)...", L"Attach File (assets/)(&A)..."));
    AppendMenuW(hFile, MF_STRING, IDM_DELETE_PAGE,    TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u524A\u9664(&D)", L"Delete Page(&D)"));
    AppendMenuW(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hImp,  MF_STRING, IDM_IMPORT_TEXT,    TR(L"Markdown / .sb / \u30C6\u30AD\u30B9\u30C8\u3092\u65B0\u898F\u53D6\u8FBC(&T)...", L"Markdown / .sb / Text as New Page(&T)..."));
    AppendMenuW(hImp,  MF_STRING, IDM_INSERT_TEXT,    TR(L"\u73FE\u5728\u306E\u30DA\u30FC\u30B8\u672C\u6587\u3078\u30C6\u30AD\u30B9\u30C8\u633F\u5165(&M)...", L"Insert Text into Current Page(&M)..."));
    AppendMenuW(hImp,  MF_SEPARATOR, 0, NULL);
    AppendMenuW(hImp,  MF_STRING, IDM_IMPORT_TEXTPACK,TR(L"TextPack (.textpack / .mdz)...", L"TextPack (.textpack / .mdz)..."));
    AppendMenuW(hImp,  MF_STRING, IDM_IMPORT_JSON,    TR(L"Cosense JSON(&I)...", L"Cosense JSON(&I)..."));
    AppendMenuW(hImp,  MF_STRING, IDM_IMPORT_CSV,     TR(L"CSV(&C)...", L"CSV(&C)..."));
    AppendMenuW(hImp,  MF_STRING, IDM_IMPORT_OBSIDIAN,TR(L"Obsidian Vault \u30D5\u30A9\u30EB\u30C0(&V)...", L"Obsidian Vault Folder(&V)..."));
    AppendMenuW(hFile, MF_POPUP,  (UINT_PTR)hImp,     TR(L"\u30A4\u30F3\u30DD\u30FC\u30C8(&I)", L"Import(&I)"));
    AppendMenuW(hExp,  MF_STRING, IDM_EXPORT_PDF,     TR(L"PDF \u3067\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u4E38\u3054\u3068\u66F8\u304D\u51FA\u3059 (A4 / \u3057\u304A\u308A\u4ED8\u304D)(&D)...", L"Export Entire Project as PDF (A4 / Bookmarks)(&D)..."));
    AppendMenuW(hExp,  MF_STRING, IDM_EXPORT_HTML,    TR(L"HTML \u66F8\u304D\u51FA\u3057 (Android/\u30D6\u30E9\u30A6\u30B6\u7528)(&H)...", L"Export HTML (Mobile/Browser)(&H)..."));
    AppendMenuW(hExp,  MF_STRING, IDM_EXPORT_TEXTPACK,TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092 TextPack \u3067\u66F8\u304D\u51FA\u3059(&P)...", L"Export Page as TextPack(&P)..."));
    AppendMenuW(hExp,  MF_STRING, IDM_EXPORT_JSON,    TR(L"Cosense JSON \u3092\u66F8\u304D\u51FA\u3059(&E)...", L"Export Cosense JSON(&E)..."));
    AppendMenuW(hFile, MF_POPUP,  (UINT_PTR)hExp,     TR(L"\u30A8\u30AF\u30B9\u30DD\u30FC\u30C8(&X)", L"Export(&X)"));
    AppendMenuW(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hFile, MF_STRING, IDM_OPEN_FILER,     TR(L"\u30D5\u30A1\u30A4\u30E9\u30FC\u3067\u30ED\u30FC\u30AB\u30EB\u3092\u958B\u304F(&L)\tCtrl+Shift+O", L"Open in External Filer(&L)\tCtrl+Shift+O"));
    AppendMenuW(hFile, MF_STRING, IDM_RELOAD,         TR(L"\u518D\u8AAD\u8FBC(&R)\tF5", L"Reload(&R)\tF5"));
    AppendMenuW(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hFile, MF_STRING, IDM_EXIT,           TR(L"\u7D42\u4E86(&Q)\tAlt+F4", L"Exit(&Q)\tAlt+F4"));

    /* Edit */
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_UNDO,      TR(L"\u5143\u306B\u623B\u3059(&U)\tCtrl+Z", L"Undo(&U)\tCtrl+Z"));
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_REDO,      TR(L"\u3084\u308A\u76F4\u3057(&R)\tCtrl+Y", L"Redo(&R)\tCtrl+Y"));
    AppendMenuW(hEdit, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_CUT,       TR(L"\u5207\u308A\u53D6\u308A(&T)\tCtrl+X", L"Cut(&T)\tCtrl+X"));
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_COPY,      TR(L"\u30B3\u30D4\u30FC(&C)\tCtrl+C", L"Copy(&C)\tCtrl+C"));
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_PASTE,     TR(L"\u8CBC\u308A\u4ED8\u3051 / \u753B\u50CF\u8CBC\u4ED8(&P)\tCtrl+V", L"Paste / Paste Image(&P)\tCtrl+V"));
    AppendMenuW(hEdit, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hEdit, MF_STRING, IDM_INSERT_IMG,     TR(L"\u753B\u50CF\u30D5\u30A1\u30A4\u30EB\u3092\u633F\u5165(&G)...", L"Insert Image File(&G)..."));
    AppendMenuW(hEdit, MF_STRING, IDM_INSERT_HOWM,    TR(L"howm \u30EA\u30DE\u30A4\u30F3\u30C0\u633F\u5165 ([\u4ECA\u65E5]+ )(&D)\tCtrl+Shift+D", L"Insert howm Reminder ([Today]+ )(&D)\tCtrl+Shift+D"));
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_INDENT,    TR(L"\u6BB5\u4E0B\u3052\tTab", L"Indent\tTab"));
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_UNIND,     TR(L"\u6BB5\u4E0A\u3052\tShift+Tab", L"Unindent\tShift+Tab"));
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_LINE_UP,   TR(L"\u884C\u3092\u4E0A\u306B\u79FB\u52D5\tAlt+\u2191", L"Move Line Up\tAlt+\u2191"));
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_LINE_DOWN, TR(L"\u884C\u3092\u4E0B\u306B\u79FB\u52D5\tAlt+\u2193", L"Move Line Down\tAlt+\u2193"));
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_JUMP,      TR(L"\u30EA\u30F3\u30AF\u5148\u3078\u79FB\u52D5(&J)\tF3", L"Jump to Link(&J)\tF3"));
    AppendMenuW(hEdit, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hEdit, MF_STRING, IDM_EDIT_GREP,      TR(L"\u5168\u6587 Grep \u691C\u7D22(&F)...\tCtrl+Shift+F", L"Full-Text Grep Search(&F)...\tCtrl+Shift+F"));
    AppendMenuW(hEdit, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hEdit, MF_STRING, IDM_CONV_TO_MD,     TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092 Markdown \u8A18\u6CD5\u3078\u5909\u63DB", L"Convert Page to Markdown Syntax"));
    AppendMenuW(hEdit, MF_STRING, IDM_CONV_TO_CS,     TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092 Cosense \u8A18\u6CD5\u3078\u5909\u63DB", L"Convert Page to Cosense Syntax"));

    /* View */
    AppendMenuW(hHomeV, MF_STRING, IDM_VIEW_HOME,     TR(L"\u30AB\u30FC\u30C9\u4E00\u89A7(&H)\tEsc", L"Card Grid(&H)\tEsc"));
    AppendMenuW(hHomeV, MF_STRING, IDM_VIEW_HOMELIST, TR(L"\u30BF\u30A4\u30C8\u30EB\u4E00\u89A7(&I)", L"Title List(&I)"));
    AppendMenuW(hHomeV, MF_STRING, IDM_VIEW_CALENDAR, TR(L"\u6708\u9593\u30AB\u30EC\u30F3\u30C0\u30FC(&K)", L"Monthly Calendar(&K)"));
    AppendMenuW(hHomeV, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hHomeV, MF_STRING, IDM_VIEW_HOME_HOWM, TR(L"\u30DB\u30FC\u30E0\u4E0A\u90E8\u306B\u4E88\u5B9A\u30FBTODO(howm)\u3092\u8868\u793A (\u3053\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8)", L"Show howm Reminders on Home (This Project)"));
    AppendMenuW(hView,  MF_POPUP,  (UINT_PTR)hHomeV,  TR(L"\u30DB\u30FC\u30E0\u8868\u793A(&H)", L"Home View(&H)"));

    AppendMenuW(hPageV, MF_STRING, IDM_VIEW_EDIT,     TR(L"1\u30DA\u30A4\u30F3 WYSIWYG (\u65E2\u5B9A)", L"1-Pane WYSIWYG Edit"));
    AppendMenuW(hPageV, MF_STRING, IDM_VIEW_READ,     TR(L"\u95B2\u89A7\u306E\u307F", L"Read View Only"));
    AppendMenuW(hPageV, MF_STRING, IDM_VIEW_SPLIT,    TR(L"2\u30DA\u30A4\u30F3\u5206\u5272 (\u7DE8\u96C6\uFF0B\u30D7\u30EC\u30D3\u30E5\u30FC)", L"2-Pane Split (Edit + Preview)"));
    AppendMenuW(hView,  MF_POPUP,  (UINT_PTR)hPageV,  TR(L"\u30DA\u30FC\u30B8\u8868\u793A\u30EC\u30A4\u30A2\u30A6\u30C8(&M)", L"Page Layout(&M)"));
    AppendMenuW(hView,  MF_SEPARATOR, 0, NULL);
    AppendMenuW(hView,  MF_STRING, IDM_VIEW_TREE,     TR(L"\u30C4\u30EA\u30FC\u30DA\u30A4\u30F3\u3092\u8868\u793A(&L)\tCtrl+Shift+L", L"Show Tree Pane(&L)\tCtrl+Shift+L"));
    AppendMenuW(hView,  MF_STRING, IDM_VIEW_RIGHTBAR, TR(L"\u53F3\u30B5\u30A4\u30C9\u30D0\u30FC\u8868\u793A (\u30AB\u30EC\u30F3\u30C0\u30FC\uFF0B2\u30DB\u30C3\u30D7)(&R)", L"Show Right Sidebar (Calendar + 2-Hop)(&R)"));
    AppendMenuW(hView,  MF_STRING, IDM_VIEW_HOWM,     TR(L"\u4E88\u5B9A\u30FBTODO (howm)(&T)...\tCtrl+Shift+T", L"Schedules & TODO (howm)(&T)...\tCtrl+Shift+T"));
    AppendMenuW(hView,  MF_STRING, IDM_VIEW_PAD,      TR(L"\u7D19\u675F\u4ED8\u7B8B(&P)...\tCtrl+Shift+P", L"Sticky Pad(&P)...\tCtrl+Shift+P"));
    AppendMenuW(hView,  MF_SEPARATOR, 0, NULL);
    AppendMenuW(hView,  MF_STRING, IDM_VIEW_BACK,      TR(L"\u623B\u308B(&B)\tAlt+\u2190", L"Back(&B)\tAlt+\u2190"));
    AppendMenuW(hView,  MF_STRING, IDM_VIEW_FWD,       TR(L"\u9032\u3080(&F)\tAlt+\u2192", L"Forward(&F)\tAlt+\u2192"));
    AppendMenuW(hView,  MF_STRING, IDM_VIEW_PREV_PAGE, TR(L"\u524D\u306E\u30DA\u30FC\u30B8\u3078\tCtrl+\u2191", L"Previous Page\tCtrl+\u2191"));
    AppendMenuW(hView,  MF_STRING, IDM_VIEW_NEXT_PAGE, TR(L"\u6B21\u306E\u30DA\u30FC\u30B8\u3078\tCtrl+\u2193", L"Next Page\tCtrl+\u2193"));
    AppendMenuW(hView,  MF_STRING, IDM_VIEW_PIN,       TR(L"\u30D4\u30F3\u7559\u3081(&I)", L"Pin Page(&I)"));
    AppendMenuW(hView,  MF_SEPARATOR, 0, NULL);
    {
        int ti;
        for (ti = 0; ti < CS_THEME_COUNT; ti++) {
            AppendMenuW(hTheme, MF_STRING, (UINT_PTR)(IDM_THEME_BASE + ti), cs_theme_name(ti));
        }
        AppendMenuW(hView, MF_POPUP, (UINT_PTR)hTheme, TR(L"\u30C6\u30FC\u30DE(&T)", L"Theme(&T)"));
    }

    /* Project */
    AppendMenuW(hProj, MF_STRING, IDM_PROJ_NEW,       TR(L"\u65B0\u898F\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u4F5C\u6210(&N)...", L"New Project(&N)..."));
    AppendMenuW(hProj, MF_STRING, IDM_PROJ_NEW_VAULT, TR(L"\u6697\u53F7\u5316\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u4F5C\u6210 (&V)...", L"New Encrypted Vault Project(&V)..."));
    AppendMenuW(hProj, MF_STRING, IDM_PROJ_ADD,       TR(L"\u65E2\u5B58\u30D5\u30A9\u30EB\u30C0\u3092\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3068\u3057\u3066\u8FFD\u52A0(&A)...", L"Add Existing Folder as Project(&A)..."));
    AppendMenuW(hProj, MF_STRING, IDM_PROJ_REMOVE,    TR(L"\u73FE\u5728\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u30EA\u30B9\u30C8\u304B\u3089\u5916\u3059(&R)", L"Remove Current Project from List(&R)"));
    AppendMenuW(hProj, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hDb,   MF_STRING, IDM_DB_RESTORE_REV, TR(L"\u5C65\u6B74\u30FB\u524A\u9664\u6E08\u307F\u30DA\u30FC\u30B8\u304B\u3089\u5FA9\u5143(&H)...", L"Restore from History / Trash(&H)..."));
    AppendMenuW(hDb,   MF_STRING, IDM_DB_RESTORE_EXT, TR(L"\u5916\u90E8 DB \u30D0\u30C3\u30AF\u30A2\u30C3\u30D7\u304B\u3089\u9078\u3093\u3067\u5FA9\u5143(&I)...", L"Restore from External DB Backup(&I)..."));
    AppendMenuW(hDb,   MF_STRING, IDM_DB_RESTORE_ALL, TR(L"DB \u304B\u3089\u5168\u30DA\u30FC\u30B8\u3092\u4E00\u62EC\u5FA9\u5143(&E)...", L"Restore All Pages from DB(&E)..."));
    AppendMenuW(hDb,   MF_SEPARATOR, 0, NULL);
    AppendMenuW(hDb,   MF_STRING, IDM_DB_BACKUP,      TR(L"DB \u30D0\u30C3\u30AF\u30A2\u30C3\u30D7\u30D5\u30A1\u30A4\u30EB\u3092\u4FDD\u5B58(&B)...", L"Save DB Backup File(&B)..."));
    AppendMenuW(hProj, MF_POPUP,  (UINT_PTR)hDb,      TR(L"\u30D0\u30C3\u30AF\u30A2\u30C3\u30D7\u30FB\u5FA9\u5143 (DB)(&B)", L"Backup & Restore (DB)(&B)"));
    AppendMenuW(hMaint, MF_STRING, IDM_EMPTY_TRASH,   TR(L"\u30B4\u30DF\u7BB1\u3092\u7A7A\u306B\u3059\u308B (\u5B8C\u5168\u524A\u9664)...", L"Empty Trash (Permanent Delete)..."));
    AppendMenuW(hMaint, MF_STRING, IDM_DB_COMPACT,    TR(L"DB \u3092\u6574\u7406\u30FB\u30B3\u30F3\u30D1\u30AF\u30C8\u5316(&C)...", L"Compact DB (Purge Trash)(&C)..."));
    AppendMenuW(hMaint, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMaint, MF_STRING, IDM_PROJ_REASSIGN_DATES,      TR(L"\u672C\u6587\u306E\u65E5\u4ED8\u304B\u3089\u65E5\u6642\u3092\u4E00\u62EC\u5272\u308A\u5F53\u3066(&D)...", L"Reassign Dates from Note Body(&D)..."));
    AppendMenuW(hMaint, MF_STRING, IDM_PROJ_CLEAN_UNUSED_IMAGES, TR(L"\u672A\u4F7F\u7528\u306E\u753B\u50CF\u30D5\u30A1\u30A4\u30EB\u3092\u524A\u9664(&G)...", L"Clean Unused Images from Store(&G)..."));
    AppendMenuW(hProj, MF_POPUP,  (UINT_PTR)hMaint,   TR(L"\u30E1\u30F3\u30C6\u30CA\u30F3\u30B9(&M)", L"Maintenance(&M)"));
    AppendMenuW(hProj, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hProj, MF_STRING, IDM_OPEN_FOLDER,    TR(L"\u73FE\u5728\u306E\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u30D5\u30A9\u30EB\u30C0\u3092\u958B\u304F(&O)", L"Open Current Project Folder(&O)"));

    /* Settings */
    AppendMenuW(hSet,  MF_STRING, IDM_SETTINGS_DLG,   TR(L"\u8A2D\u5B9A(&S)...\tCtrl+,", L"Settings(&S)...\tCtrl+,"));
    AppendMenuW(hSet,  MF_SEPARATOR, 0, NULL);
    AppendMenuW(hSet,  MF_STRING, IDM_EXT_STATUS,     TR(L"\u30D7\u30E9\u30B0\u30A4\u30F3\u30FBDLL \u8AAD\u8FBC\u72B6\u614B\u3092\u78BA\u8A8D...", L"Check Loaded Plugins / DLLs..."));

    /* Help */
    AppendMenuW(hHelp, MF_STRING, IDM_HELP_KEYS,      TR(L"\u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8(&K)\tF1", L"Syntax Cheatsheet(&K)\tF1"));
    AppendMenuW(hHelp, MF_STRING, IDM_HELP_HTML,      TR(L"\u8A73\u7D30\u30D8\u30EB\u30D7\u3092\u958B\u304F(&H)", L"Open Full Help(&H)"));
    AppendMenuW(hHelp, MF_STRING, IDM_HELP_OPEN_PROJ, TR(L"help \u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u958B\u304F(&P)", L"Open help Project(&P)"));
    AppendMenuW(hHelp, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hHelp, MF_STRING, IDM_HELP_ABOUT,     TR(L"\u30D0\u30FC\u30B8\u30E7\u30F3\u60C5\u5831(&A)...", L"About HopNote(&A)..."));

    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hFile, TR(L"\u30D5\u30A1\u30A4\u30EB(&F)", L"File(&F)"));
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hEdit, TR(L"\u7DE8\u96C6(&E)", L"Edit(&E)"));
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hView, TR(L"\u8868\u793A(&V)", L"View(&V)"));
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hProj, TR(L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8(&P)", L"Project(&P)"));
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hSet,  TR(L"\u8A2D\u5B9A(&S)", L"Settings(&S)"));
    AppendMenuW(hBar, MF_POPUP, (UINT_PTR)hHelp, TR(L"\u30D8\u30EB\u30D7(&H)", L"Help(&H)"));
    return hBar;
}

static void refresh_localized_controls(void)
{
    int i;
    g_app.rctx.ui_lang = g_app.ui_lang;

    /* Sort combobox */
    if (g_app.h_sort) {
        SendMessageW(g_app.h_sort, CB_RESETCONTENT, 0, 0);
        SendMessageW(g_app.h_sort, CB_ADDSTRING, 0, (LPARAM)TR(L"\u66F4\u65B0\u65E5\u9806", L"Updated"));
        SendMessageW(g_app.h_sort, CB_ADDSTRING, 0, (LPARAM)TR(L"\u4F5C\u6210\u65E5\u9806", L"Created"));
        SendMessageW(g_app.h_sort, CB_ADDSTRING, 0, (LPARAM)TR(L"\u30BF\u30A4\u30C8\u30EB\u9806", L"Title"));
        SendMessageW(g_app.h_sort, CB_ADDSTRING, 0, (LPARAM)TR(L"\u30EA\u30F3\u30AF\u6570\u9806", L"Links"));
        SendMessageW(g_app.h_sort, CB_ADDSTRING, 0, (LPARAM)TR(L"\u6700\u8FD1\u898B\u305F\u9806", L"Recent"));
        SendMessageW(g_app.h_sort, CB_SETCURSEL, (WPARAM)g_app.sort_mode, 0);
    }

    /* Formatting toolbar labels */
    {
        static const wchar_t *flbls_ja[FMT_BTN_COUNT] = {
            L"MD", L"H1", L"H2", L"B", L"I", L"S", L"U",
            L"\u2022", L"\u2611", L">", L"</>", L"\u30EA\u30F3\u30AF", L"#\u30BF\u30B0", L"\u753B\u50CF", L"\u672C\u6587\u8AAD\u8FBC",
            L"\u4E88\u5B9A\u25BE", L"\u2191", L"\u2193", L"\u6DFB\u4ED8", L"\u5B9A\u578B\u25BE", L"?", L"\u524A\u9664", L"\u8868\u25BE"
        };
        static const wchar_t *flbls_en[FMT_BTN_COUNT] = {
            L"MD", L"H1", L"H2", L"B", L"I", L"S", L"U",
            L"\u2022", L"\u2611", L">", L"</>", L"Link", L"#Tag", L"Img", L"Insert",
            L"Plan\u25BE", L"\u2191", L"\u2193", L"File", L"Snip\u25BE", L"?", L"Del", L"Tbl\u25BE"
        };
        const wchar_t **fl = g_app.ui_lang ? flbls_en : flbls_ja;
        for (i = 1; i < FMT_BTN_COUNT; i++) {
            if (g_app.h_fmt[i]) SetWindowTextW(g_app.h_fmt[i], fl[i]);
        }
    }

    /* Read-only action bar labels */
    {
        static const wchar_t *rlbls_ja[READ_BTN_COUNT] = {
            L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F",
            L"\u5185\u8535\u30A8\u30C7\u30A3\u30BF\u3067\u7DE8\u96C6",
            L"\u8907\u88FD",
            L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u79FB\u52D5\u25BE",
            L"\u6DFB\u4ED8",
            L"\u524A\u9664",
            L"?"
        };
        static const wchar_t *rlbls_en[READ_BTN_COUNT] = {
            L"External Editor",
            L"Built-in Editor",
            L"Copy",
            L"Move Project\u25BE",
            L"Attach",
            L"Delete",
            L"?"
        };
        const wchar_t **rl = g_app.ui_lang ? rlbls_en : rlbls_ja;
        for (i = 0; i < READ_BTN_COUNT; i++) {
            if (g_app.h_read_btn[i]) SetWindowTextW(g_app.h_read_btn[i], rl[i]);
        }
    }
    if (g_app.h_tools_btn) SetWindowTextW(g_app.h_tools_btn, TR(L"\u30C4\u30FC\u30EB\u25BE", L"Tools\u25BE"));
    if (g_app.h_set_btn)   SetWindowTextW(g_app.h_set_btn,   TR(L"\u8A2D\u5B9A", L"Prefs"));
    if (g_app.h_fmt_more)  SetWindowTextW(g_app.h_fmt_more,  TR(L"\u305D\u306E\u4ED6\u25BE", L"More\u25BE"));
}

static void rebuild_toolbar_tooltips(HWND hwnd)
{
    HINSTANCE hi = GetModuleHandleW(NULL);
    if (g_app.h_tt) {
        DestroyWindow(g_app.h_tt);
        g_app.h_tt = NULL;
    }
    g_app.h_tt = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
                                 WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                 CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                 hwnd, NULL, hi, NULL);
    if (!g_app.h_tt) return;
    SendMessageW(g_app.h_tt, TTM_ACTIVATE, TRUE, 0);
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_proj,      TR(L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u5207\u66FF", L"Switch Project"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_tree_btn,  TR(L"\u30C4\u30EA\u30FC\u30DA\u30A4\u30F3\u5207\u66FF [Ctrl+Shift+L]", L"Toggle Tree Pane [Ctrl+Shift+L]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_home,      TR(L"\u30DB\u30FC\u30E0 (\u30AB\u30FC\u30C9\u4E00\u89A7) [Esc]", L"Home (Card Grid) [Esc]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_back,      TR(L"\u623B\u308B [Alt+\u2190]", L"Back [Alt+\u2190]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fwd,       TR(L"\u9032\u3080 [Alt+\u2192]", L"Forward [Alt+\u2192]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_new,       TR(L"\u65B0\u898F\u30DA\u30FC\u30B8 [Ctrl+N] (Shift+\u30AF\u30EA\u30C3\u30AF\u3067\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u76F4\u8D77\u52D5)", L"New Page [Ctrl+N] (Shift+Click: External Editor)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_grep,      TR(L"\u5168\u6587 Grep \u691C\u7D22 [Ctrl+Shift+F]", L"Full-Text Grep Search [Ctrl+Shift+F]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_filer,     TR(L"\u30D5\u30A1\u30A4\u30E9\u30FC\u3067\u30ED\u30FC\u30AB\u30EB\u3092\u958B\u304F [Ctrl+Shift+O]", L"Open Folder in Filer [Ctrl+Shift+O]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_howm,      TR(L"\u4E88\u5B9A\u30FBTODO (howm \u30EA\u30DE\u30A4\u30F3\u30C0) [Ctrl+Shift+T]", L"Schedules & TODO (howm) [Ctrl+Shift+T]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_clip_btn,  TR(L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u304B\u3089\u65B0\u898F\u30E1\u30E2 [Ctrl+Alt+V] (Shift+\u30AF\u30EA\u30C3\u30AF\u3067\u81EA\u52D5\u76E3\u8996ON/OFF)", L"Scrap from Clipboard [Ctrl+Alt+V] (Shift+Click: Auto-Watch)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_pad_btn,   TR(L"\u7D19\u675F\u4ED8\u7B8B (\u30D1\u30E9\u30D1\u30E9\u30E1\u30E2) [Ctrl+Shift+P / Ctrl+Alt+S]", L"Sticky Pad [Ctrl+Shift+P / Ctrl+Alt+S]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_srch_clr,  TR(L"\u30D5\u30A3\u30EB\u30BF\u3092\u89E3\u9664 (\u5165\u529B\u6B04\u3092\u30AF\u30EA\u30A2) [Esc]", L"Clear Filter [Esc]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_srch_hist, TR(L"\u30D5\u30A3\u30EB\u30BF\u5C65\u6B74 (\u30AF\u30EA\u30C3\u30AF\u3067\u9078\u629E / Shift+\u30AF\u30EA\u30C3\u30AF\u30FB\u30B5\u30D6\u30E1\u30CB\u30E5\u30FC\u3067\u524A\u9664) [Alt+\u2193]", L"Filter History (Click to apply / Shift+Click to delete) [Alt+\u2193]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_list_btn,  TR(L"\u30BF\u30A4\u30C8\u30EB\u4E00\u89A7 / \u30AB\u30FC\u30C9\u8868\u793A\u5207\u66FF", L"Toggle Title List / Card Grid"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_cal_btn,   TR(L"\u6708\u9593\u30AB\u30EC\u30F3\u30C0\u30FC\u8868\u793A / \u30AB\u30FC\u30C9\u8868\u793A\u5207\u66FF", L"Toggle Monthly Calendar / Card Grid"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_view,      TR(L"\u8868\u793A\u30E2\u30FC\u30C9\u5207\u66FF (\u7DE8\u96C6/\u95B2\u89A7/\u5206\u5272)", L"Switch View Mode (Edit / Read / Split)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_pin,       TR(L"\u30D4\u30F3\u7559\u3081", L"Pin Page"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_theme,     TR(L"\u30C6\u30FC\u30DE\u5207\u66FF (\u30AF\u30EA\u30C3\u30AF\u3067\u6B21\u306E\u30C6\u30FC\u30DE)", L"Switch Theme (Click for next theme)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_help_btn,  TR(L"\u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8 [F1] (Shift+\u30AF\u30EA\u30C3\u30AF\u3067 help \u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3092\u958B\u304F)", L"Syntax Cheatsheet [F1] (Shift+Click: Open help project)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_tools_btn, TR(L"\u30C4\u30FC\u30EB (\u4E88\u5B9A\u30FBTODO / \u4ED8\u7B8B / \u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9 / \u30D5\u30A1\u30A4\u30E9\u30FC / \u30C6\u30FC\u30DE / \u30D8\u30EB\u30D7)", L"Tools (TODO / Sticky Pad / Clipboard / Filer / Theme / Help)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_set_btn,   TR(L"\u8A2D\u5B9A\u753B\u9762\u3092\u958B\u304F [Ctrl+,]", L"Open Settings [Ctrl+,]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt_more,  TR(L"\u305D\u306E\u4ED6\u306E\u66F8\u5F0F\u30FB\u30DA\u30FC\u30B8\u64CD\u4F5C (\u4E0B\u7DDA / \u884C\u79FB\u52D5 / \u672C\u6587\u633F\u5165 / \u6DFB\u4ED8 / \u30D8\u30EB\u30D7 / \u524A\u9664)", L"More Formatting & Page Actions (Underline / Move Line / Insert Text / Attach / Help / Delete)"));

    /* Formatting toolbar tooltips (all 22 buttons) */
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[0],    TR(L"\u66F8\u5F0F\u30D0\u30FC\u306E\u633F\u5165\u8A18\u6CD5\u3092\u5207\u66FF (Markdown \u21D4 Cosense)", L"Toggle Insert Syntax (Markdown \u21D4 Cosense)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[1],    TR(L"\u5927\u898B\u51FA\u3057 (# / [*** ]) [Ctrl+1]", L"Heading 1 (# / [*** ]) [Ctrl+1]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[2],    TR(L"\u4E2D\u898B\u51FA\u3057 (## / [** ]) [Ctrl+2]", L"Heading 2 (## / [** ]) [Ctrl+2]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[3],    TR(L"\u592A\u5B57 (*** / [* ]) [Ctrl+B]", L"Bold (**text** / [* text]) [Ctrl+B]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[4],    TR(L"\u659C\u4F53 (*text* / [/ text]) [Ctrl+I]", L"Italic (*text* / [/ text]) [Ctrl+I]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[5],    TR(L"\u6253\u3061\u6D88\u3057\u7DDA (~~text~~ / [- text])", L"Strikethrough (~~text~~ / [- text])"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[6],    TR(L"\u4E0B\u7DDA ([_ text])", L"Underline ([_ text])"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[7],    TR(L"\u7B87\u6761\u66F8\u304D (- \u9805\u76EE / \u884C\u982D\u30B9\u30DA\u30FC\u30B9)", L"Bullet List (- item / indent)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[8],    TR(L"\u30C1\u30A7\u30C3\u30AF\u30EA\u30B9\u30C8 (- [ ] \u30BF\u30B9\u30AF)", L"Task Checkbox (- [ ] task)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[9],    TR(L"\u5F15\u7528 (> \u5F15\u7528\u6587)", L"Blockquote (> quote)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[10],   TR(L"\u30A4\u30F3\u30E9\u30A4\u30F3\u30B3\u30FC\u30C9 (`code`)", L"Inline Code (`code`)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[11],   TR(L"\u30DA\u30FC\u30B8\u30EA\u30F3\u30AF\u3092\u633F\u5165 ([[\u30EA\u30F3\u30AF]] / [\u30EA\u30F3\u30AF]) [Ctrl+L]", L"Insert Page Link ([[Link]] / [Link]) [Ctrl+L]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[12],   TR(L"\u30BF\u30B0\u3092\u633F\u5165 (#\u30BF\u30B0)", L"Insert Tag (#tag)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[13],   TR(L"\u753B\u50CF\u30D5\u30A1\u30A4\u30EB\u3092\u9078\u3093\u3067\u633F\u5165 (image/ \u3078\u4FDD\u5B58)", L"Insert Image File (saved to image/)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[14],   TR(L"\u30C6\u30AD\u30B9\u30C8\u30D5\u30A1\u30A4\u30EB\u304B\u3089\u672C\u6587\u3092\u633F\u5165", L"Insert Text from File"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[15],   TR(L"\u4E88\u5B9A\u30FBTODO (howm \u30EA\u30DE\u30A4\u30F3\u30C0) \u3092\u9078\u3093\u3067\u633F\u5165", L"Insert Schedule / TODO (howm)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[16],   TR(L"\u884C\u3092\u4E0A\u306B\u79FB\u52D5 [Alt+\u2191]", L"Move Line Up [Alt+\u2191]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[17],   TR(L"\u884C\u3092\u4E0B\u306B\u79FB\u52D5 [Alt+\u2193]", L"Move Line Down [Alt+\u2193]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[18],   TR(L"\u30D5\u30A1\u30A4\u30EB\u3092\u6DFB\u4ED8 (assets/<\u30C9\u30AD\u30E5\u30E1\u30F3\u30C8\u540D>/)", L"Attach File (assets/<doc>/)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[19],   TR(L"\u5B9A\u578B\u6587\u30B9\u30CB\u30DA\u30C3\u30C8\u3092\u633F\u5165 (snippets/ \u30FB\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u306F Ctrl+Alt+I)", L"Insert Snippet (snippets/ or Ctrl+Alt+I)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[20],   TR(L"\u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8\u3092\u958B\u304F [F1 / Ctrl+/]", L"Open Syntax Cheatsheet [F1 / Ctrl+/]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[21],   TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u524A\u9664 (\u30B4\u30DF\u7BB1\u5C65\u6B74\u3078\u9000\u907F)", L"Delete This Page (Move to Trash)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_fmt[22],   TR(L"\u8868\u306E\u633F\u5165\u30FB\u81EA\u52D5\u6574\u5F62\u30FB\u884C/\u5217\u8FFD\u52A0\u30FBExcel/TSV\u8CBC\u308A\u4ED8\u3051 (Tab\u3067\u30BB\u30EB\u79FB\u52D5)", L"Table: Insert / Auto-Format / Add Row & Col / Paste Excel TSV (Tab: Next Cell)"));

    /* Read-only action bar tooltips */
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_read_btn[0], TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F [Ctrl+E]", L"Open in External Editor [Ctrl+E]"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_read_btn[1], TR(L"1\u30DA\u30A4\u30F3 WYSIWYG \u7DE8\u96C6\u30E2\u30FC\u30C9\u306B\u5207\u308A\u66FF\u3048", L"Switch to Built-in WYSIWYG Editor"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_read_btn[2], TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u8907\u88FD", L"Duplicate This Page"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_read_btn[3], TR(L"\u5225\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u3078\u79FB\u52D5 (\u753B\u50CF\u30FB\u6DFB\u4ED8\u3082\u540C\u68B1\u79FB\u52D5)", L"Move to Another Project (with images & files)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_read_btn[4], TR(L"\u30D5\u30A1\u30A4\u30EB\u3092\u6DFB\u4ED8 (assets/)", L"Attach File (assets/)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_read_btn[5], TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u524A\u9664 (\u30B4\u30DF\u7BB1\u5C65\u6B74\u3078\u9000\u907F)", L"Delete This Page (Move to Trash)"));
    add_toolbar_tooltip(g_app.h_tt, hwnd, g_app.h_read_btn[6], TR(L"\u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8\u3092\u958B\u304F [F1 / Ctrl+/]", L"Open Syntax Cheatsheet [F1 / Ctrl+/]"));
}

static void apply_ui_language(void)
{
    HMENU old_m = g_app.h_menubar;
    g_app.rctx.ui_lang = g_app.ui_lang;
    g_app.h_menubar = create_main_menubar();
    SetMenu(g_app.hwnd, g_app.h_menubar);
    if (old_m) DestroyMenu(old_m);
    DrawMenuBar(g_app.hwnd);
    refresh_localized_controls();
    rebuild_toolbar_tooltips(g_app.hwnd);
    update_toolbar_labels();
    update_window_title();
    refresh_tree();
    InvalidateRect(g_app.hwnd, NULL, TRUE);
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
        g_app.h_srch_clr  = CreateWindowW(L"BUTTON", L"\u00D7", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_SRCH_CLR,  hi, NULL);
        g_app.h_srch_hist = CreateWindowW(L"BUTTON", L"\u25BE", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_SRCH_HIST, hi, NULL);
        g_app.h_sort  = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 0, 0, hwnd, (HMENU)IDC_CMB_SORT, hi, NULL);
        g_app.h_list_btn = CreateWindowW(L"BUTTON", L"\u4E00\u89A7", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_HOMELIST, hi, NULL);
        g_app.h_cal_btn  = CreateWindowW(L"BUTTON", L"\u66A6", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_CALENDAR, hi, NULL);
        g_app.h_view  = CreateWindowW(L"BUTTON", L"\u5206\u5272", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_VIEW, hi, NULL);
        g_app.h_pin   = CreateWindowW(L"BUTTON", L"\u2606", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_PIN, hi, NULL);
        g_app.h_theme = CreateWindowW(L"BUTTON", L"\u6697", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_THEME, hi, NULL);
        g_app.h_help_btn = CreateWindowW(L"BUTTON", L"?", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_HELP, hi, NULL);
        g_app.h_tools_btn = CreateWindowW(L"BUTTON", TR(L"\u30C4\u30FC\u30EB\u25BE", L"Tools\u25BE"), WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_TOOLS, hi, NULL);
        SendMessageW(g_app.h_tools_btn, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        g_app.h_set_btn   = CreateWindowW(L"BUTTON", TR(L"\u8A2D\u5B9A", L"Prefs"), WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)IDC_BTN_SETTINGS, hi, NULL);
        SendMessageW(g_app.h_set_btn, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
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
                L"\u2022", L"\u2611", L">", L"</>", L"\u30EA\u30F3\u30AF", L"#\u30BF\u30B0", L"\u753B\u50CF", L"\u672C\u6587\u8AAD\u8FBC",
                L"\u4E88\u5B9A\u25BE", L"\u2191", L"\u2193", L"\u6DFB\u4ED8", L"\u5B9A\u578B\u25BE", L"?", L"\u524A\u9664", L"\u8868\u25BE"
            };
            int i;
            for (i = 0; i < FMT_BTN_COUNT; i++) {
                g_app.h_fmt[i] = CreateWindowW(L"BUTTON", flbls[i], WS_CHILD | BS_OWNERDRAW,
                                               0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)(IDC_FMT_MODE + i), hi, NULL);
                SendMessageW(g_app.h_fmt[i], WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
            }
            g_app.h_fmt_more = CreateWindowW(L"BUTTON", TR(L"\u305D\u306E\u4ED6\u25BE", L"More\u25BE"), WS_CHILD | BS_OWNERDRAW,
                                             0, 0, 0, 0, hwnd, (HMENU)IDC_FMT_MORE, hi, NULL);
            SendMessageW(g_app.h_fmt_more, WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
            {
                static const wchar_t *rlbls[READ_BTN_COUNT] = {
                    L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F",
                    L"\u5185\u8535\u30A8\u30C7\u30A3\u30BF\u3067\u7DE8\u96C6",
                    L"\u8907\u88FD",
                    L"\u30D7\u30ED\u30B8\u30A7\u30AF\u30C8\u79FB\u52D5\u25BE",
                    L"\u6DFB\u4ED8",
                    L"\u524A\u9664",
                    L"?"
                };
                for (i = 0; i < READ_BTN_COUNT; i++) {
                    g_app.h_read_btn[i] = CreateWindowW(L"BUTTON", rlbls[i], WS_CHILD | BS_OWNERDRAW,
                                                        0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)(IDC_READ_EXTED + i), hi, NULL);
                    SendMessageW(g_app.h_read_btn[i], WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
                }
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
            g_app.h_tree_iml = build_tree_image_list();
            if (g_app.h_tree_iml)
                TreeView_SetImageList(g_app.h_tree, g_app.h_tree_iml, TVSIL_NORMAL);
            TreeView_SetBkColor(g_app.h_tree, g_app.rctx.th.panel_bg);
            TreeView_SetTextColor(g_app.h_tree, g_app.rctx.th.text);
            TreeView_SetLineColor(g_app.h_tree, g_app.rctx.th.border);
        }

        {
            HWND ctrls[] = { g_app.h_proj, g_app.h_tree_btn, g_app.h_home, g_app.h_back, g_app.h_fwd, g_app.h_new, g_app.h_grep, g_app.h_filer, g_app.h_howm, g_app.h_clip_btn, g_app.h_pad_btn,
                             g_app.h_srch, g_app.h_srch_clr, g_app.h_srch_hist, g_app.h_sort, g_app.h_list_btn, g_app.h_cal_btn, g_app.h_view, g_app.h_pin, g_app.h_theme, g_app.h_ac_list };
            int i;
            for (i = 0; i < (int)(sizeof(ctrls) / sizeof(ctrls[0])); i++)
                SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_app.hfont_ui, TRUE);
        }
        SendMessageW(g_app.h_editor, WM_SETFONT, (WPARAM)g_app.hfont_edit, TRUE);

        refresh_localized_controls();
        refresh_project_combo();

        g_app.orig_editor_proc = (WNDPROC)SetWindowLongPtrW(g_app.h_editor, GWLP_WNDPROC, (LONG_PTR)editor_sub_proc);
        g_app.orig_srch_proc   = (WNDPROC)SetWindowLongPtrW(g_app.h_srch,   GWLP_WNDPROC, (LONG_PTR)srch_sub_proc);

        rebuild_toolbar_tooltips(hwnd);

        tray_add(hwnd);
        register_all_hotkeys(hwnd);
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
            if (nm->code == TVN_KEYDOWN) {
                NMTVKEYDOWN *kd = (NMTVKEYDOWN *)lParam;
                if ((GetKeyState(VK_CONTROL) & 0x8000) && kd->wVKey == 'E') {
                    int pidx = resolve_ext_editor_target_page();
                    if (pidx >= 0) open_page_in_external_editor(pidx);
                    return 0;
                }
                if (kd->wVKey == VK_F1) {
                    show_cheatsheet_window();
                    return 0;
                }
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
                            AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
                            AppendMenuW(hm, MF_STRING, IDM_EMPTY_TRASH, L"\u30B4\u30DF\u7BB1\u3092\u7A7A\u306B\u3059\u308B (\u5B8C\u5168\u524A\u9664)...");
                            cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                            DestroyMenu(hm);
                            if (cmd == IDM_CTX_RESTORE)
                                restore_trash_revision((int64_t)(-(INT_PTR)it.lParam - 1000));
                            else if (cmd == IDM_EMPTY_TRASH)
                                do_empty_trash();
                        } else if (it.lParam == (LPARAM)-1) {
                            wchar_t tlbl[128] = L"";
                            TVITEMW tit;
                            memset(&tit, 0, sizeof(tit));
                            tit.mask = TVIF_TEXT;
                            tit.hItem = ht.hItem;
                            tit.pszText = tlbl;
                            tit.cchTextMax = 128;
                            if (TreeView_GetItem(g_app.h_tree, &tit) && wcsncmp(tlbl, L"\u30B4\u30DF\u7BB1", 3) == 0) {
                                HMENU hm = CreatePopupMenu();
                                int cmd;
                                AppendMenuW(hm, MF_STRING, IDM_EMPTY_TRASH, L"\u30B4\u30DF\u7BB1\u3092\u7A7A\u306B\u3059\u308B (\u5B8C\u5168\u524A\u9664)...");
                                cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                                DestroyMenu(hm);
                                if (cmd == IDM_EMPTY_TRASH)
                                    do_empty_trash();
                            }
                        } else if (pidx >= 0 && pidx < g_app.store.count) {
                            HMENU hm = CreatePopupMenu();
                            int cmd;
                            AppendMenuW(hm, MF_STRING, IDM_CTX_OPEN, L"\u958B\u304F");
                            AppendMenuW(hm, MF_STRING, IDM_CTX_EXT_ED, L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F");
                            AppendMenuW(hm, MF_STRING, IDM_CTX_DUP, L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u8907\u88FD...");
                            AppendMenuW(hm, MF_STRING, IDM_CTX_TEXTPACK, L"TextPack (.textpack) \u3067\u66F8\u304D\u51FA\u3059...");
                            append_move_to_project_submenu(hm);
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
                            } else if (cmd == IDM_CTX_DUP) {
                                duplicate_page_by_index(pidx);
                            } else if (cmd == IDM_CTX_TEXTPACK) {
                                do_export_textpack_page(pidx);
                            } else if (cmd >= IDM_MOVE_PROJ_BASE && cmd < IDM_MOVE_PROJ_BASE + g_app.proj_cnt) {
                                move_page_to_project_idx(pidx, cmd - IDM_MOVE_PROJ_BASE);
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
        } else if (wParam == TIMER_FILTER_HIST) {
            KillTimer(hwnd, TIMER_FILTER_HIST);
            if (g_app.query_text[0])
                filter_hist_add(g_app.query_text);
        }
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == IDC_EDITOR && code == EN_CHANGE) {
            if (!g_app.in_style_update && !g_app.on_home && g_app.cur_page >= 0) {
                DWORD s = 0, e = 0;
                g_app.dirty = 1;
                SetTimer(hwnd, TIMER_AUTOSAVE, 450, NULL);
                SetTimer(hwnd, TIMER_STYLE, 160, NULL);
                sync_live_preview_from_editor();
                SendMessageW(g_app.h_editor, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
                undo_push(g_app.live_text, s, e, 1);
                update_window_title();
                update_status_bar();
                ac_update();
            }
            return 0;
        }
        if (id == IDC_EDIT_SRCH && code == EN_CHANGE) {
            GetWindowTextW(g_app.h_srch, g_app.query_text, 256);
            if (g_app.query_text[0])
                SetTimer(hwnd, TIMER_FILTER_HIST, 1200, NULL);
            else
                KillTimer(hwnd, TIMER_FILTER_HIST);
            if (!g_app.on_home && g_app.query_text[0]) {
                show_home();
            } else {
                refresh_query();
            }
            if (g_app.h_srch_clr) InvalidateRect(g_app.h_srch_clr, NULL, TRUE);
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
            if (s >= 0 && s <= 4) {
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
        case IDC_BTN_SRCH_CLR:
            KillTimer(hwnd, TIMER_FILTER_HIST);
            g_app.query_text[0] = L'\0';
            if (g_app.h_srch)
                SetWindowTextW(g_app.h_srch, L"");
            refresh_query();
            if (g_app.h_srch_clr) InvalidateRect(g_app.h_srch_clr, NULL, TRUE);
            if (g_app.h_srch) SetFocus(g_app.h_srch);
            break;
        case IDC_BTN_SRCH_HIST:
            show_filter_history_menu();
            break;
        case IDC_BTN_HOME:
        case IDM_VIEW_HOME:
            show_home();
            break;
        case IDC_BTN_HOMELIST:
            if (!g_app.on_home) {
                g_app.home_list_mode = 1;
                g_app.grid_scroll = 0;
                save_ini();
                show_home();
            } else {
                g_app.home_list_mode = (g_app.home_list_mode == 1) ? 0 : 1;
                g_app.grid_scroll = 0;
                save_ini();
                update_toolbar_labels();
                if (g_app.h_cal_btn) InvalidateRect(g_app.h_cal_btn, NULL, TRUE);
                update_menu_checks();
                InvalidateRect(hwnd, NULL, FALSE);
            }
            break;
        case IDM_VIEW_HOMELIST:
            g_app.home_list_mode = (g_app.home_list_mode == 1) ? 0 : 1;
            g_app.grid_scroll = 0;
            save_ini();
            if (!g_app.on_home) {
                show_home();
            } else {
                update_toolbar_labels();
                if (g_app.h_cal_btn) InvalidateRect(g_app.h_cal_btn, NULL, TRUE);
                update_menu_checks();
                InvalidateRect(hwnd, NULL, FALSE);
            }
            break;
        case IDC_BTN_CALENDAR:
        case IDM_VIEW_HOME_HOWM:
            g_app.home_howm_show = !g_app.home_howm_show;
            save_project_home_howm();
            refresh_home_howm();
            layout_controls();
            update_menu_checks();
            InvalidateRect(hwnd, NULL, FALSE);
            break;
        case IDM_VIEW_CALENDAR:
            calendar_ensure_ym();
            if (!g_app.on_home) {
                g_app.home_list_mode = 2;
                g_app.grid_scroll = 0;
                save_ini();
                show_home();
            } else {
                g_app.home_list_mode = (g_app.home_list_mode == 2) ? 0 : 2;
                g_app.grid_scroll = 0;
                save_ini();
                update_toolbar_labels();
                if (g_app.h_cal_btn) InvalidateRect(g_app.h_cal_btn, NULL, TRUE);
                update_menu_checks();
                InvalidateRect(hwnd, NULL, FALSE);
            }
            break;
        case IDC_BTN_TREE:
        case IDM_VIEW_TREE:
            g_app.show_tree = !g_app.show_tree;
            save_ini();
            layout_controls();
            update_toolbar_labels();
            InvalidateRect(hwnd, NULL, FALSE);
            break;
        case IDM_VIEW_RIGHTBAR:
            g_app.show_right_sidebar = !g_app.show_right_sidebar;
            g_app.hops_scroll = 0;
            save_ini();
            layout_controls();
            update_menu_checks();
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
        case IDM_VIEW_PREV_PAGE:
            navigate_adjacent_page(-1);
            break;
        case IDM_VIEW_NEXT_PAGE:
            navigate_adjacent_page(1);
            break;
        case IDC_BTN_NEW:
            if (GetKeyState(VK_SHIFT) & 0x8000) create_new_page_external_prompt();
            else create_new_page_prompt();
            break;
        case IDM_NEW_PAGE:
            create_new_page_prompt();
            break;
        case IDM_NEW_EXT_ED:
            create_new_page_external_prompt();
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
        case IDM_SEARCH_CREATE:
            g_app.search_enter_create = !g_app.search_enter_create;
            save_ini();
            update_toolbar_labels();
            break;
        case IDC_BTN_SETTINGS:
        case IDM_SETTINGS_DLG:
            open_settings_dialog(hwnd);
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
        case IDM_PROJ_NEW_VAULT:
            do_create_vault_project();
            break;
        case IDM_PROJ_ADD:
            do_add_project_folder();
            break;
        case IDM_PROJ_REMOVE:
            do_remove_current_project();
            break;
        case IDM_PROJ_REASSIGN_DATES:
            do_reassign_dates_from_body(1);
            break;
        case IDM_PROJ_CLEAN_UNUSED_IMAGES:
            do_clean_unused_images();
            break;
        case IDM_LANG_JA:
            g_app.ui_lang = 0;
            save_ini();
            apply_ui_language();
            break;
        case IDM_LANG_EN:
            g_app.ui_lang = 1;
            save_ini();
            apply_ui_language();
            break;
        case IDM_DB_RESTORE_REV:
            do_db_restore_revision();
            break;
        case IDM_DB_RESTORE_EXT:
            do_db_restore_from_external_file();
            break;
        case IDM_DB_RESTORE_ALL:
            do_db_restore_all();
            break;
        case IDM_DB_BACKUP:
            do_db_backup();
            break;
        case IDM_EMPTY_TRASH:
            do_empty_trash();
            break;
        case IDM_DB_COMPACT:
            do_db_compact();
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
            g_app.theme_id = (g_app.theme_id + 1) % CS_THEME_COUNT;
            cs_render_set_theme(&g_app.rctx, g_app.theme_id);
            g_app.dark_mode = g_app.rctx.dark_mode;
            update_theme_brushes();
            save_ini();
            update_toolbar_labels();
            update_menu_checks();
            {
                wchar_t msg[128];
                _snwprintf(msg, 127, L"\u30C6\u30FC\u30DE: %ls", cs_theme_name(g_app.theme_id));
                msg[127] = L'\0';
                SetWindowTextW(g_app.h_status, msg);
            }
            InvalidateRect(hwnd, NULL, TRUE);
            InvalidateRect(g_app.h_editor, NULL, TRUE);
            apply_wysiwyg_styles();
            break;
        case IDM_VIEW_DARK:
            g_app.theme_id = g_app.dark_mode ? CS_THEME_LIGHT : CS_THEME_DARK;
            cs_render_set_theme(&g_app.rctx, g_app.theme_id);
            g_app.dark_mode = g_app.rctx.dark_mode;
            update_theme_brushes();
            save_ini();
            update_toolbar_labels();
            update_menu_checks();
            InvalidateRect(hwnd, NULL, TRUE);
            InvalidateRect(g_app.h_editor, NULL, TRUE);
            apply_wysiwyg_styles();
            break;
        case IDM_THEME_BASE + 0:
        case IDM_THEME_BASE + 1:
        case IDM_THEME_BASE + 2:
        case IDM_THEME_BASE + 3:
        case IDM_THEME_BASE + 4:
        case IDM_THEME_BASE + 5:
        case IDM_THEME_BASE + 6:
        case IDM_THEME_BASE + 7:
        case IDM_THEME_BASE + 8:
            g_app.theme_id = LOWORD(wParam) - IDM_THEME_BASE;
            cs_render_set_theme(&g_app.rctx, g_app.theme_id);
            g_app.dark_mode = g_app.rctx.dark_mode;
            update_theme_brushes();
            save_ini();
            update_toolbar_labels();
            update_menu_checks();
            {
                wchar_t msg[128];
                _snwprintf(msg, 127, L"\u30C6\u30FC\u30DE: %ls", cs_theme_name(g_app.theme_id));
                msg[127] = L'\0';
                SetWindowTextW(g_app.h_status, msg);
            }
            InvalidateRect(hwnd, NULL, TRUE);
            InvalidateRect(g_app.h_editor, NULL, TRUE);
            apply_wysiwyg_styles();
            break;
        case IDM_VIEW_BEVEL:
            g_app.bevel_style = !g_app.bevel_style;
            g_app.rctx.bevel_style = g_app.bevel_style;
            save_ini();
            update_toolbar_labels();
            update_menu_checks();
            InvalidateRect(hwnd, NULL, TRUE);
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
            show_fmt_tag_menu();
            break;
        case IDM_HK_SCRAP: do_edit_hotkey(0); break;
        case IDM_HK_PAD:   do_edit_hotkey(1); break;
        case IDM_HK_HELP:  do_edit_hotkey(2); break;
        case IDM_HK_SNIP:  do_edit_hotkey(3); break;
        case IDC_FMT_IMG:
            do_insert_image_dialog();
            break;
        case IDC_FMT_INFILE:
        case IDM_INSERT_TEXT:
            do_insert_text_file_body();
            break;
        case IDC_FMT_HOWM:
            show_fmt_howm_menu();
            break;
        case IDC_FMT_TABLE:
            show_fmt_table_menu();
            break;
        case IDC_FMT_UP:
        case IDM_EDIT_LINE_UP:
            editor_move_line(-1);
            break;
        case IDC_FMT_DOWN:
        case IDM_EDIT_LINE_DOWN:
            editor_move_line(1);
            break;
        case IDC_FMT_ATTACH:
        case IDC_READ_ATTACH:
        case IDM_ATTACH_FILE:
            do_attach_file_dialog();
            break;
        case IDC_FMT_SNIP:
            show_snippets_popup(0);
            break;
        case IDM_TRAY_SNIP:
            show_snippets_popup(1);
            break;
        case IDC_BTN_TOOLS: {
            HMENU hm = CreatePopupMenu();
            HMENU hTh = CreatePopupMenu();
            RECT br;
            int ti;
            AppendMenuW(hm, MF_STRING, IDM_VIEW_HOWM,  TR(L"\u4E88\u5B9A\u30FBTODO (howm) (Ctrl+Shift+T)", L"Schedules & TODO (Ctrl+Shift+T)"));
            AppendMenuW(hm, MF_STRING, IDM_VIEW_PAD,   TR(L"\u7D19\u675F\u4ED8\u7B8B (Ctrl+Shift+P)", L"Sticky Pad (Ctrl+Shift+P)"));
            AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
            AppendMenuW(hm, MF_STRING, IDM_CLIP_SCRAP, TR(L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u304B\u3089\u65B0\u898F\u30E1\u30E2 (Ctrl+Alt+V)", L"New Note from Clipboard (Ctrl+Alt+V)"));
            AppendMenuW(hm, MF_STRING | (g_app.clip_watch ? MF_CHECKED : 0),
                        IDM_CLIP_WATCH, TR(L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u81EA\u52D5\u76E3\u8996", L"Auto-Watch Clipboard"));
            AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
            AppendMenuW(hm, MF_STRING, IDM_OPEN_FILER, TR(L"\u30D5\u30A1\u30A4\u30E9\u30FC\u3067\u958B\u304F (Ctrl+Shift+O)", L"Open in External Filer (Ctrl+Shift+O)"));
            AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
            for (ti = 0; ti < CS_THEME_COUNT; ti++) {
                AppendMenuW(hTh, MF_STRING | (g_app.theme_id == ti ? MF_CHECKED : 0),
                            (UINT_PTR)(IDM_THEME_BASE + ti), cs_theme_name(ti));
            }
            AppendMenuW(hm, MF_POPUP, (UINT_PTR)hTh, TR(L"\u30C6\u30FC\u30DE\u5207\u66FF", L"Theme"));
            AppendMenuW(hm, MF_STRING, IDM_SETTINGS_DLG, TR(L"\u8A2D\u5B9A... (Ctrl+,)", L"Settings... (Ctrl+,)"));
            AppendMenuW(hm, MF_STRING, IDM_HELP_KEYS, TR(L"\u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8 (F1)", L"Syntax Cheatsheet (F1)"));
            GetWindowRect(g_app.h_tools_btn, &br);
            TrackPopupMenu(hm, TPM_LEFTALIGN | TPM_TOPALIGN, br.left, br.bottom, 0, hwnd, NULL);
            DestroyMenu(hm);
            break;
        }
        case IDC_FMT_MORE: {
            HMENU hm = CreatePopupMenu();
            RECT br;
            AppendMenuW(hm, MF_STRING, IDC_FMT_UNDER,      TR(L"\u4E0B\u7DDA ([_ text])", L"Underline ([_ text])"));
            AppendMenuW(hm, MF_STRING, IDM_EDIT_LINE_UP,   TR(L"\u884C\u3092\u4E0A\u306B\u79FB\u52D5 (Alt+\u2191)", L"Move Line Up (Alt+\u2191)"));
            AppendMenuW(hm, MF_STRING, IDM_EDIT_LINE_DOWN, TR(L"\u884C\u3092\u4E0B\u306B\u79FB\u52D5 (Alt+\u2193)", L"Move Line Down (Alt+\u2193)"));
            AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
            AppendMenuW(hm, MF_STRING, IDM_INSERT_TEXT,    TR(L"\u30C6\u30AD\u30B9\u30C8\u30D5\u30A1\u30A4\u30EB\u304B\u3089\u672C\u6587\u3092\u633F\u5165...", L"Insert Text from File..."));
            AppendMenuW(hm, MF_STRING, IDM_ATTACH_FILE,    TR(L"\u30D5\u30A1\u30A4\u30EB\u3092\u6DFB\u4ED8 (assets/)...", L"Attach File (assets/)..."));
            AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
            AppendMenuW(hm, MF_STRING, IDM_HELP_KEYS,      TR(L"\u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8 (F1)", L"Syntax Cheatsheet (F1)"));
            AppendMenuW(hm, MF_STRING, IDM_DELETE_PAGE,    TR(L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u524A\u9664", L"Delete This Page"));
            GetWindowRect(g_app.h_fmt_more, &br);
            TrackPopupMenu(hm, TPM_LEFTALIGN | TPM_TOPALIGN, br.left, br.bottom, 0, hwnd, NULL);
            DestroyMenu(hm);
            break;
        }
        case IDC_BTN_HELP:
            if (GetKeyState(VK_SHIFT) & 0x8000)
                SendMessageW(hwnd, WM_COMMAND, IDM_HELP_OPEN_PROJ, 0);
            else
                show_cheatsheet_window();
            break;
        case IDC_FMT_HELP:
        case IDC_READ_HELP:
            show_cheatsheet_window();
            break;
        case IDC_FMT_DEL:
        case IDC_READ_DEL:
            SendMessageW(hwnd, WM_COMMAND, IDM_DELETE_PAGE, 0);
            break;
        case IDC_READ_EXTED:
        case IDM_OPEN_EXT_ED: {
            int pidx = resolve_ext_editor_target_page();
            if (pidx >= 0) open_page_in_external_editor(pidx);
            break;
        }
        case IDC_READ_EDIT:
            g_app.view_mode = VIEW_EDIT;
            layout_controls();
            update_toolbar_labels();
            update_menu_checks();
            if (g_app.h_editor) SetFocus(g_app.h_editor);
            InvalidateRect(hwnd, NULL, FALSE);
            break;
        case IDC_READ_DUP:
        case IDM_DUPLICATE_PAGE:
            if (!g_app.on_home && g_app.cur_page >= 0)
                duplicate_page_by_index(g_app.cur_page);
            break;
        case IDC_READ_MOVE:
        case IDM_MOVE_TO_PROJ:
            if (!g_app.on_home && g_app.cur_page >= 0 && g_app.proj_cnt > 1) {
                HMENU hm = CreatePopupMenu();
                POINT pt;
                int i, cmd;
                for (i = 0; i < g_app.proj_cnt; i++) {
                    if (i == g_app.cur_proj) continue;
                    AppendMenuW(hm, MF_STRING, (UINT_PTR)(IDM_MOVE_PROJ_BASE + i), g_app.projects[i].name);
                }
                GetCursorPos(&pt);
                cmd = (int)TrackPopupMenu(hm, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, pt.x, pt.y, 0, hwnd, NULL);
                DestroyMenu(hm);
                if (cmd >= IDM_MOVE_PROJ_BASE && cmd < IDM_MOVE_PROJ_BASE + g_app.proj_cnt)
                    move_page_to_project_idx(g_app.cur_page, cmd - IDM_MOVE_PROJ_BASE);
            }
            break;
        case IDM_SET_EXT_ED:
            do_select_external_editor();
            break;
        case IDM_CLR_EXT_ED:
            g_app.ext_editor[0] = L'\0';
            save_ini();
            break;
        case IDM_SET_EXT_VIEWER:
            do_select_external_viewer();
            break;
        case IDM_CLR_EXT_VIEWER:
            g_app.ext_viewer[0] = L'\0';
            save_ini();
            break;
        case IDM_EDIT_UNDO:   editor_do_undo(); break;
        case IDM_EDIT_REDO:   editor_do_redo(); break;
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
        case IDM_IMPORT_CSV:
            do_import_csv();
            break;
        case IDM_EXPORT_TEXTPACK:
            if (!g_app.on_home && g_app.cur_page >= 0)
                do_export_textpack_page(g_app.cur_page);
            break;
        case IDM_IMPORT_TEXTPACK:
            do_import_textpack_dialog();
            break;
        case IDM_EXPORT_JSON:
            do_export_json();
            break;
        case IDM_EXPORT_PDF: {
            OPENFILENAMEW ofn;
            wchar_t path[MAX_PATH * 2] = L"";
            const wchar_t *pname = (g_app.cur_proj >= 0 && g_app.cur_proj < g_app.proj_cnt)
                                   ? g_app.projects[g_app.cur_proj].name : L"hopnote";
            flush_current_page();
            if (g_app.store.count <= 0) {
                MessageBoxW(hwnd, TR(L"\u66F8\u304D\u51FA\u3059\u30DA\u30FC\u30B8\u304C\u3042\u308A\u307E\u305B\u3093\u3002", L"No pages to export."),
                            APP_TITLE, MB_OK | MB_ICONINFORMATION);
                break;
            }
            _snwprintf(path, MAX_PATH * 2 - 1, L"%ls.pdf", pname);
            path[MAX_PATH * 2 - 1] = L'\0';
            memset(&ofn, 0, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = L"PDF Document (*.pdf)\0*.pdf\0All Files (*.*)\0*.*\0";
            ofn.lpstrFile = path;
            ofn.nMaxFile = MAX_PATH * 2;
            ofn.lpstrDefExt = L"pdf";
            ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
            if (GetSaveFileNameW(&ofn)) {
                HCURSOR old_cur = SetCursor(LoadCursorW(NULL, IDC_WAIT));
                int pages = hopnote_export_project_pdf(hwnd, &g_app.store, &g_app.rctx,
                                                       pname, g_app.sort_mode, path, g_app.ui_lang);
                SetCursor(old_cur);
                if (pages > 0) {
                    wchar_t msg[MAX_PATH * 2 + 128];
                    _snwprintf(msg, MAX_PATH * 2 + 127,
                               TR(L"PDF \u3092\u66F8\u304D\u51FA\u3057\u307E\u3057\u305F (%d \u30DA\u30FC\u30B8 / A4):\n%ls",
                                  L"Exported PDF (%d pages / A4):\n%ls"),
                               pages, path);
                    msg[MAX_PATH * 2 + 127] = L'\0';
                    MessageBoxW(hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
                } else {
                    MessageBoxW(hwnd, TR(L"PDF \u306E\u66F8\u304D\u51FA\u3057\u306B\u5931\u6557\u3057\u307E\u3057\u305F\u3002", L"Failed to export PDF."),
                                APP_TITLE, MB_OK | MB_ICONERROR);
                }
            }
            break;
        }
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
            show_cheatsheet_window();
            break;
        case IDM_HELP_HTML: {
            wchar_t exe_dir[MAX_PATH * 2], path[MAX_PATH * 2];
            const wchar_t *candidates[3];
            int i, found = 0;
            get_exe_dir(exe_dir, MAX_PATH * 2);
            candidates[0] = g_app.ui_lang ? L"help_en.html" : L"help_ja.html";
            candidates[1] = g_app.ui_lang ? L"help_ja.html" : L"help_en.html";
            candidates[2] = L"help.html";
            for (i = 0; i < 3 && !found; i++) {
                _snwprintf(path, MAX_PATH * 2 - 1, L"%ls\\%ls", exe_dir, candidates[i]);
                path[MAX_PATH * 2 - 1] = L'\0';
                if (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) { found = 1; break; }
                _snwprintf(path, MAX_PATH * 2 - 1, L"%ls\\..\\%ls", exe_dir, candidates[i]);
                path[MAX_PATH * 2 - 1] = L'\0';
                if (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) { found = 1; break; }
            }
            if (found) {
                ShellExecuteW(hwnd, L"open", path, NULL, NULL, SW_SHOWNORMAL);
            } else {
                MessageBoxW(hwnd,
                    TR(L"help_ja.html \u304C\u898B\u3064\u304B\u308A\u307E\u305B\u3093\u3002\n\u5B9F\u884C\u30D5\u30A1\u30A4\u30EB\u3068\u540C\u3058\u30D5\u30A9\u30EB\u30C0\u306B\u914D\u7F6E\u3057\u3066\u304F\u3060\u3055\u3044\u3002",
                       L"help_en.html was not found.\nPlease place it in the same folder as hopnote.exe."),
                    L"HopNote", MB_OK | MB_ICONINFORMATION);
            }
            break;
        }
        case IDM_HELP_ABOUT: {
            wchar_t msg[512];
            _snwprintf(msg, 511,
                TR(L"HopNote %ls\n"
                   L"\u30D3\u30EB\u30C9\u65E5\u6642: %ls\n\n"
                   L"Win32 \u30CD\u30A4\u30C6\u30A3\u30D6 (Pure C / GDI / SQLite FTS5)\n"
                   L"2\u30DB\u30C3\u30D7\u30EA\u30F3\u30AF\u5BFE\u5FDC \u8D85\u8EFD\u91CF\u30ED\u30FC\u30AB\u30EB\u30E1\u30E2\u74B0\u5883\n\n"
                   L"https://github.com/ppxbpfiles/hopnote",
                   L"HopNote %ls\n"
                   L"Build Date: %ls\n\n"
                   L"Win32 Native (Pure C / GDI / SQLite FTS5)\n"
                   L"Ultra-lightweight Local 2-Hop Card Note Environment\n\n"
                   L"https://github.com/ppxbpfiles/hopnote"),
                HN_W(HOPNOTE_VERSION), HN_W(HOPNOTE_BUILD_DATE));
            msg[511] = L'\0';
            MessageBoxW(hwnd, msg, TR(L"HopNote \u306E\u30D0\u30FC\u30B8\u30E7\u30F3\u60C5\u5831", L"About HopNote"), MB_OK | MB_ICONINFORMATION);
            break;
        }
        case IDM_HELP_OPEN_PROJ: {
            wchar_t exe_dir[MAX_PATH * 2], help_dir[MAX_PATH * 2];
            get_exe_dir(exe_dir, MAX_PATH * 2);
            _snwprintf(help_dir, MAX_PATH * 2 - 1, L"%ls\\projects\\help", exe_dir);
            help_dir[MAX_PATH * 2 - 1] = L'\0';
            ensure_help_project();
            switch_project(help_dir);
            break;
        }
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

    case WM_LBUTTONDOWN: {
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        POINT pt = { x, y };
        if (!g_app.on_home && PtInRect(&g_app.rc_preview, pt)) {
            int view_h = g_app.rc_preview.bottom - g_app.rc_preview.top;
            int max_s = g_app.prev_content_h - view_h;
            SetFocus(hwnd);
            if (max_s > 0 && x >= g_app.rc_preview.right - 16) {
                int track_h = view_h - 8;
                double ratio = track_h > 0 ? (double)(y - (g_app.rc_preview.top + 4)) / (double)track_h : 0.0;
                if (ratio < 0.0) ratio = 0.0;
                if (ratio > 1.0) ratio = 1.0;
                g_app.prev_scroll = (int)(ratio * (double)max_s);
                g_app.prev_sb_drag = 1;
                SetCapture(hwnd);
                InvalidateRect(hwnd, &g_app.rc_preview, FALSE);
                return 0;
            }
        }
        if (!g_app.on_home && PtInRect(&g_app.rc_hops, pt)) {
            int view_h = g_app.rc_hops.bottom - g_app.rc_hops.top;
            int max_s = g_app.hops_content_h - view_h;
            if (max_s > 0 && x >= g_app.rc_hops.right - 16) {
                int track_h = view_h - 8;
                double ratio = track_h > 0 ? (double)(y - (g_app.rc_hops.top + 4)) / (double)track_h : 0.0;
                if (ratio < 0.0) ratio = 0.0;
                if (ratio > 1.0) ratio = 1.0;
                g_app.hops_scroll = (int)(ratio * (double)max_s);
                g_app.hops_sb_drag = 1;
                SetCapture(hwnd);
                InvalidateRect(hwnd, &g_app.rc_hops, FALSE);
                return 0;
            }
        }
        return 0;
    }

    case WM_MOUSEMOVE: {
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        POINT pt = { x, y };
        if (g_app.hops_sb_drag) {
            int view_h = g_app.rc_hops.bottom - g_app.rc_hops.top;
            int max_s = g_app.hops_content_h - view_h;
            if (max_s > 0 && view_h > 8) {
                double ratio = (double)(y - (g_app.rc_hops.top + 4)) / (double)(view_h - 8);
                if (ratio < 0.0) ratio = 0.0;
                if (ratio > 1.0) ratio = 1.0;
                g_app.hops_scroll = (int)(ratio * (double)max_s);
                InvalidateRect(hwnd, &g_app.rc_hops, FALSE);
            }
            return 0;
        }
        if (g_app.prev_sb_drag) {
            int view_h = g_app.rc_preview.bottom - g_app.rc_preview.top;
            int max_s = g_app.prev_content_h - view_h;
            if (max_s > 0 && view_h > 8) {
                double ratio = (double)(y - (g_app.rc_preview.top + 4)) / (double)(view_h - 8);
                if (ratio < 0.0) ratio = 0.0;
                if (ratio > 1.0) ratio = 1.0;
                g_app.prev_scroll = (int)(ratio * (double)max_s);
                InvalidateRect(hwnd, &g_app.rc_preview, FALSE);
            }
            return 0;
        }
        if (g_app.on_home) {
            if (!IsRectEmpty(&g_app.rc_home_howm) && PtInRect(&g_app.rc_home_howm, pt)) {
                int hit_any = (PtInRect(&g_app.home_howm_all_rc, pt) || PtInRect(&g_app.home_howm_hide_rc, pt)) ? 1 : 0;
                int k;
                for (k = 0; !hit_any && k < g_app.home_howm_cnt && k < 5; k++) {
                    if (PtInRect(&g_app.home_howm_item_rc[k], pt)) hit_any = 1;
                }
                SetCursor(LoadCursorW(NULL, hit_any ? IDC_HAND : IDC_ARROW));
                return 0;
            }
            int hi = cs_hit_test(&g_app.grid_hits, x, y);
            int kind = (hi >= 0) ? g_app.grid_hits.items[hi].kind : -1;
            int hp = (hi >= 0 && (kind == 0 || kind == 14)) ? g_app.grid_hits.items[hi].page_idx : -1;
            if (hp != g_app.grid_hover_page) {
                g_app.grid_hover_page = hp;
                InvalidateRect(hwnd, &g_app.rc_grid, FALSE);
            }
            SetCursor(LoadCursorW(NULL, (kind == 0 || kind == 10 || kind == 11 || kind == 13 || kind == 14) ? IDC_HAND : IDC_ARROW));
        } else {
            if (PtInRect(&g_app.rc_minical, pt)) {
                int hi = cs_hit_test(&g_app.minical_hits, x, y);
                SetCursor(LoadCursorW(NULL, (hi >= 0) ? IDC_HAND : IDC_ARROW));
            } else if (PtInRect(&g_app.rc_hops, pt)) {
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
        if (g_app.on_home && g_app.home_list_mode == 2 && PtInRect(&g_app.rc_grid, pt)) {
            int hi = cs_hit_test(&g_app.grid_hits, x, y);
            if (hi >= 0 && g_app.grid_hits.items[hi].kind == 12) {
                if (g_app.cal_schedule_only)
                    add_schedule_for_date(g_app.grid_hits.items[hi].page_idx, L'@');
                else
                    create_new_page_for_date(g_app.grid_hits.items[hi].page_idx);
                return 0;
            }
        }
        if (!g_app.on_home && PtInRect(&g_app.rc_preview, pt)) {
            int hi = cs_hit_test(&g_app.prev_hits, x, y);
            if (hi >= 0 && g_app.prev_hits.items[hi].kind == 3) {
                open_image_in_external_viewer(g_app.prev_hits.items[hi].target);
                return 0;
            }
            if (hi >= 0 && g_app.prev_hits.items[hi].kind == 4) {
                launch_local_file_path(g_app.prev_hits.items[hi].target);
                return 0;
            }
            if (hi >= 0 && g_app.prev_hits.items[hi].kind == 2) {
                ShellExecuteW(hwnd, L"open", g_app.prev_hits.items[hi].target, NULL, NULL, SW_SHOWNORMAL);
                return 0;
            }
            if (g_app.view_mode == VIEW_READ) {
                g_app.view_mode = VIEW_EDIT;
                layout_controls();
                update_toolbar_labels();
                update_menu_checks();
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
        if (g_app.hops_sb_drag) {
            g_app.hops_sb_drag = 0;
            ReleaseCapture();
            InvalidateRect(hwnd, &g_app.rc_hops, FALSE);
            return 0;
        }
        if (g_app.prev_sb_drag) {
            g_app.prev_sb_drag = 0;
            ReleaseCapture();
            return 0;
        }
        if (g_app.on_home) {
            if (!IsRectEmpty(&g_app.rc_home_howm) && PtInRect(&g_app.rc_home_howm, pt)) {
                int k;
                if (PtInRect(&g_app.home_howm_all_rc, pt)) {
                    show_howm_window();
                    return 0;
                }
                if (PtInRect(&g_app.home_howm_hide_rc, pt)) {
                    g_app.home_howm_show = 0;
                    save_project_home_howm();
                    layout_controls();
                    update_menu_checks();
                    InvalidateRect(hwnd, NULL, FALSE);
                    return 0;
                }
                for (k = 0; k < g_app.home_howm_cnt && k < 5; k++) {
                    if (PtInRect(&g_app.home_howm_item_rc[k], pt)) {
                        open_page_by_index(g_app.home_howm_items[k].page_idx, 1);
                        return 0;
                    }
                }
                return 0;
            }
            int hi = cs_hit_test(&g_app.grid_hits, x, y);
            if (hi >= 0) {
                const CsHitItem *it = &g_app.grid_hits.items[hi];
                if (it->kind == 0 || it->kind == 14) {
                    if (GetKeyState(VK_SHIFT) & 0x8000)
                        open_page_in_external_editor(it->page_idx);
                    else
                        open_page_by_index(it->page_idx, 1);
                } else if (it->kind == 10) {
                    if (it->page_idx == 2) {
                        g_app.cal_schedule_only = !g_app.cal_schedule_only;
                        save_ini();
                        InvalidateRect(hwnd, &g_app.rc_grid, FALSE);
                    } else if (it->page_idx == 3) {
                        do_reassign_dates_from_body(1);
                    } else {
                        calendar_shift_month(it->page_idx);
                    }
                } else if (it->kind == 11) {
                    POINT sp = { x, y };
                    ClientToScreen(hwnd, &sp);
                    show_calendar_add_menu(it->page_idx, sp.x, sp.y);
                } else if (it->kind == 13) {
                    POINT sp = { x, y };
                    ClientToScreen(hwnd, &sp);
                    show_calendar_day_menu(it->page_idx, sp.x, sp.y);
                }
            }
        } else if (PtInRect(&g_app.rc_imgstrip, pt)) {
            int hi = cs_hit_test(&g_app.imgstrip_hits, x, y);
            if (hi >= 0 && g_app.imgstrip_hits.items[hi].target[0]) {
                open_image_in_external_viewer(g_app.imgstrip_hits.items[hi].target);
            }
        } else if (PtInRect(&g_app.rc_attstrip, pt)) {
            int hi = cs_hit_test(&g_app.attstrip_hits, x, y);
            if (hi >= 0 && g_app.attstrip_hits.items[hi].target[0]) {
                ShellExecuteW(hwnd, L"open", g_app.attstrip_hits.items[hi].target, NULL, NULL, SW_SHOWNORMAL);
            }
        } else if (PtInRect(&g_app.rc_preview, pt)) {
            int hi = cs_hit_test(&g_app.prev_hits, x, y);
            if (hi >= 0) {
                const CsHitItem *it = &g_app.prev_hits.items[hi];
                if (it->kind == 3)
                    open_image_in_external_viewer(it->target);
                else if (it->kind == 4)
                    launch_local_file_path(it->target);
                else
                    open_page_by_title(it->target, 1);
            }
        } else if (PtInRect(&g_app.rc_minical, pt)) {
            int hi = cs_hit_test(&g_app.minical_hits, x, y);
            if (hi >= 0) {
                const CsHitItem *it = &g_app.minical_hits.items[hi];
                if (it->kind == 10) {
                    calendar_shift_month(it->page_idx);
                } else if (it->kind == 12) {
                    int ymd = it->page_idx;
                    int y = ymd / 10000, m = (ymd / 100) % 100, d = ymd % 100;
                    CsCalEntry entries[16];
                    int cnt = cs_calendar_collect_day_entries(&g_app.store, g_app.query_idx, g_app.query_cnt,
                                                              g_app.sort_mode, 0, y, m, d, entries, 16);
                    if (cnt == 1) {
                        open_page_by_index(entries[0].page_idx, 1);
                    } else {
                        POINT sp = { x, y };
                        ClientToScreen(hwnd, &sp);
                        show_calendar_day_menu(ymd, sp.x, sp.y);
                    }
                }
            }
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
            if (hi >= 0 && g_app.grid_hits.items[hi].kind == 14) {
                int pidx = g_app.grid_hits.items[hi].page_idx;
                unsigned long long off_u = 0;
                wchar_t ek = L'@';
                const wchar_t *colon = wcschr(g_app.grid_hits.items[hi].target, L':');
                if (colon) {
                    off_u = _wcstoui64(g_app.grid_hits.items[hi].target, NULL, 10);
                    if (colon[1]) ek = colon[1];
                }
                {
                    HMENU hm = CreatePopupMenu();
                    POINT pt = { x, y };
                    int cmd;
                    ClientToScreen(hwnd, &pt);
                    AppendMenuW(hm, MF_STRING, IDM_CAL_TOGGLE_DONE,
                                (ek == L'.') ? L"\u672A\u5B8C\u4E86\u306B\u623B\u3059 (@)" : L"\u5B8C\u4E86\u306B\u3059\u308B (.)");
                    AppendMenuW(hm, MF_SEPARATOR, 0, NULL);
                    AppendMenuW(hm, MF_STRING, IDM_CTX_OPEN, L"\u5143\u306E\u30E1\u30E2\u3092\u958B\u304F");
                    AppendMenuW(hm, MF_STRING, IDM_CTX_EXT_ED, L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F");
                    SetForegroundWindow(hwnd);
                    cmd = TrackPopupMenu(hm, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                    PostMessageW(hwnd, WM_NULL, 0, 0);
                    DestroyMenu(hm);
                    if (cmd == IDM_CAL_TOGGLE_DONE)
                        toggle_calendar_event_done(pidx, (size_t)off_u);
                    else if (cmd == IDM_CTX_OPEN)
                        open_page_by_index(pidx, 1);
                    else if (cmd == IDM_CTX_EXT_ED)
                        open_page_in_external_editor(pidx);
                }
            } else if (hi >= 0 && g_app.grid_hits.items[hi].kind == 12) {
                POINT sp = { x, y };
                ClientToScreen(hwnd, &sp);
                show_calendar_day_menu(g_app.grid_hits.items[hi].page_idx, sp.x, sp.y);
            } else if (hi >= 0 && g_app.grid_hits.items[hi].kind == 0) {
                int pidx = g_app.grid_hits.items[hi].page_idx;
                HMENU hm = CreatePopupMenu();
                POINT pt = { x, y };
                int cmd;
                ClientToScreen(hwnd, &pt);
                AppendMenuW(hm, MF_STRING, IDM_CTX_OPEN, L"\u958B\u304F");
                AppendMenuW(hm, MF_STRING, IDM_CTX_EXT_ED, L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3067\u958B\u304F (Shift+\u30AF\u30EA\u30C3\u30AF)");
                AppendMenuW(hm, MF_STRING, IDM_CTX_DUP, L"\u3053\u306E\u30DA\u30FC\u30B8\u3092\u8907\u88FD...");
                AppendMenuW(hm, MF_STRING, IDM_CTX_TEXTPACK, L"TextPack (.textpack) \u3067\u66F8\u304D\u51FA\u3059...");
                append_move_to_project_submenu(hm);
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
                } else if (cmd == IDM_CTX_DUP) {
                    duplicate_page_by_index(pidx);
                } else if (cmd == IDM_CTX_TEXTPACK) {
                    do_export_textpack_page(pidx);
                } else if (cmd >= IDM_MOVE_PROJ_BASE && cmd < IDM_MOVE_PROJ_BASE + g_app.proj_cnt) {
                    move_page_to_project_idx(pidx, cmd - IDM_MOVE_PROJ_BASE);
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
        } else {
            POINT pt = { x, y };
            if (PtInRect(&g_app.rc_minical, pt)) {
                int hi = cs_hit_test(&g_app.minical_hits, x, y);
                if (hi >= 0 && g_app.minical_hits.items[hi].kind == 12) {
                    POINT sp = { x, y };
                    ClientToScreen(hwnd, &sp);
                    show_calendar_day_menu(g_app.minical_hits.items[hi].page_idx, sp.x, sp.y);
                }
            } else if (PtInRect(&g_app.rc_imgstrip, pt)) {
                int hi = cs_hit_test(&g_app.imgstrip_hits, x, y);
                if (hi >= 0 && g_app.imgstrip_hits.items[hi].target[0]) {
                    POINT sp = { x, y };
                    ClientToScreen(hwnd, &sp);
                    show_image_context_menu(g_app.imgstrip_hits.items[hi].target, sp.x, sp.y);
                }
            } else if (PtInRect(&g_app.rc_preview, pt)) {
                int hi = cs_hit_test(&g_app.prev_hits, x, y);
                if (hi >= 0 && g_app.prev_hits.items[hi].kind == 3 && g_app.prev_hits.items[hi].target[0]) {
                    POINT sp = { x, y };
                    ClientToScreen(hwnd, &sp);
                    show_image_context_menu(g_app.prev_hits.items[hi].target, sp.x, sp.y);
                }
            }
        }
        return 0;
    }

    case WM_MOUSEWHEEL: {
        POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        int step = (delta > 0) ? -72 : 72;
        ScreenToClient(hwnd, &pt);
        if (g_app.on_home) {
            if (g_app.home_list_mode == 2) {
                calendar_shift_month((delta > 0) ? -1 : 1);
                return 0;
            }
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
        } else if (PtInRect(&g_app.rc_minical, pt)) {
            calendar_shift_month((delta > 0) ? -1 : 1);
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
                int force_path = ((GetKeyState(VK_CONTROL) | GetKeyState(VK_MENU)) & 0x8000) ? 1 : 0;
                if (!g_app.on_home && g_app.cur_page >= 0) {
                    if (!force_path && (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY)) &&
                        is_supported_img_ext(fpath)) {
                        wchar_t rel[MAX_PATH];
                        if (cs_store_copy_asset_file(&g_app.store, current_page_doc_name(), fpath, rel, MAX_PATH))
                            insert_image_token_and_show(rel);
                    } else {
                        insert_file_path_link(fpath);
                    }
                } else if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
                    do_import_obsidian_vault(fpath);
                } else if (ext && _wcsicmp(ext, L".json") == 0) {
                    do_import_json_path(fpath);
                } else if (ext && _wcsicmp(ext, L".csv") == 0) {
                    int cnt = 0;
                    flush_current_page();
                    if (cs_store_import_vant_csv(&g_app.store, fpath, &cnt)) {
                        wchar_t msg[128];
                        db_cache_sync_store(&g_app.db, &g_app.store);
                        _snwprintf(msg, 127, L"CSV \u304B\u3089 %d \u30DA\u30FC\u30B8\u3092\u8AAD\u307F\u8FBC\u307F\u307E\u3057\u305F\u3002", cnt);
                        msg[127] = L'\0';
                        MessageBoxW(g_app.hwnd, msg, APP_TITLE, MB_OK | MB_ICONINFORMATION);
                        refresh_tree();
                        show_home();
                    }
                } else if (ext && (_wcsicmp(ext, L".textpack") == 0 || _wcsicmp(ext, L".mdz") == 0)) {
                    do_import_textpack_path(fpath);
                } else if (ext && (_wcsicmp(ext, L".md") == 0 || _wcsicmp(ext, L".sb") == 0 ||
                                   _wcsicmp(ext, L".scb") == 0 || _wcsicmp(ext, L".txt") == 0)) {
                    int idx;
                    flush_current_page();
                    idx = cs_store_import_text_file(&g_app.store, fpath);
                    if (idx >= 0) open_page_by_index(idx, 1);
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
        if (ctrl && wParam == 'E') {
            int pidx = resolve_ext_editor_target_page();
            if (pidx >= 0) open_page_in_external_editor(pidx);
            return 0;
        }
        if (wParam == VK_F1 || (ctrl && wParam == VK_OEM_2)) {
            show_cheatsheet_window();
            return 0;
        }
        if (ctrl && shift && wParam == 'N') {
            create_new_page_external_prompt();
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
        /* Keyboard scrolling in preview / reading pane */
        if (!g_app.on_home && (g_app.rc_preview.bottom > g_app.rc_preview.top)) {
            int view_h = g_app.rc_preview.bottom - g_app.rc_preview.top;
            int max_s = g_app.prev_content_h - view_h;
            int ns = g_app.prev_scroll;
            int handled = 0;
            if (max_s < 0) max_s = 0;
            if (wParam == VK_DOWN)       { ns += 56; handled = 1; }
            else if (wParam == VK_UP)    { ns -= 56; handled = 1; }
            else if (wParam == VK_NEXT)  { ns += (view_h > 60 ? view_h - 48 : 120); handled = 1; }
            else if (wParam == VK_PRIOR) { ns -= (view_h > 60 ? view_h - 48 : 120); handled = 1; }
            else if (wParam == VK_SPACE) { ns += (shift ? -(view_h > 60 ? view_h - 48 : 120) : (view_h > 60 ? view_h - 48 : 120)); handled = 1; }
            else if (wParam == VK_HOME)  { ns = 0; handled = 1; }
            else if (wParam == VK_END)   { ns = max_s; handled = 1; }
            if (handled) {
                if (ns < 0) ns = 0;
                if (ns > max_s) ns = max_s;
                g_app.prev_scroll = ns;
                InvalidateRect(hwnd, &g_app.rc_preview, FALSE);
                return 0;
            }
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
        else if (wParam == HOTKEY_HELP) show_cheatsheet_window();
        else if (wParam == HOTKEY_SNIPPET) show_snippets_popup(1);
        return 0;

    case WM_SHOW_CHEATSHEET:
        if (!g_app.h_help_wnd || !IsWindowVisible(g_app.h_help_wnd))
            show_cheatsheet_window();
        else
            SetForegroundWindow(g_app.h_help_wnd);
        return 0;

    case WM_SHOW_MAIN:
        ShowWindow(hwnd, SW_SHOW);
        ShowWindow(hwnd, SW_RESTORE);
        SetForegroundWindow(hwnd);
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
        unregister_all_hotkeys(hwnd);
        set_clip_watch(0);
        tray_remove(hwnd);
        if (g_app.h_pad_wnd && IsWindow(g_app.h_pad_wnd)) DestroyWindow(g_app.h_pad_wnd);
        if (g_app.h_help_wnd && IsWindow(g_app.h_help_wnd)) DestroyWindow(g_app.h_help_wnd);
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (g_app.h_tree_iml) {
            ImageList_Destroy(g_app.h_tree_iml);
            g_app.h_tree_iml = NULL;
        }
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
    OleInitialize(NULL);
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
        int cli_help = 0, cli_new_ext = 0, cli_new = 0;
        wchar_t cli_title[CS_MAX_TITLE] = L"";
        wchar_t cli_proj[MAX_PATH * 2] = L"";
        int argc = 0;
        LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (argv) {
            int ai;
            for (ai = 1; ai < argc; ai++) {
                if (_wcsicmp(argv[ai], L"--help") == 0 || _wcsicmp(argv[ai], L"-h") == 0 ||
                    _wcsicmp(argv[ai], L"--cheatsheet") == 0 || _wcsicmp(argv[ai], L"/?") == 0) {
                    cli_help = 1;
                } else if (_wcsicmp(argv[ai], L"--new-ext") == 0 || _wcsicmp(argv[ai], L"-ne") == 0) {
                    cli_new_ext = 1;
                    if (ai + 1 < argc && argv[ai + 1][0] != L'-') {
                        wcsncpy(cli_title, argv[++ai], CS_MAX_TITLE - 1);
                        cli_title[CS_MAX_TITLE - 1] = L'\0';
                    }
                } else if (_wcsicmp(argv[ai], L"--new") == 0 || _wcsicmp(argv[ai], L"-n") == 0) {
                    cli_new = 1;
                    if (ai + 1 < argc && argv[ai + 1][0] != L'-') {
                        wcsncpy(cli_title, argv[++ai], CS_MAX_TITLE - 1);
                        cli_title[CS_MAX_TITLE - 1] = L'\0';
                    }
                } else if ((_wcsicmp(argv[ai], L"--project") == 0 || _wcsicmp(argv[ai], L"-p") == 0) && ai + 1 < argc) {
                    wcsncpy(cli_proj, argv[++ai], MAX_PATH * 2 - 1);
                    cli_proj[MAX_PATH * 2 - 1] = L'\0';
                }
            }
            LocalFree(argv);
        }

        load_ini(notes_dir, MAX_PATH * 2);
        def_ext = g_app.store.default_ext;

        if (cli_proj[0]) {
            if (wcschr(cli_proj, L'\\') || wcschr(cli_proj, L'/') || (cli_proj[0] && cli_proj[1] == L':')) {
                wcsncpy(notes_dir, cli_proj, MAX_PATH * 2 - 1);
                notes_dir[MAX_PATH * 2 - 1] = L'\0';
            } else {
                wchar_t exe_dir[MAX_PATH * 2];
                get_exe_dir(exe_dir, MAX_PATH * 2);
                if (_wcsicmp(cli_proj, L"notes") == 0)
                    _snwprintf(notes_dir, MAX_PATH * 2 - 1, L"%ls\\notes", exe_dir);
                else
                    _snwprintf(notes_dir, MAX_PATH * 2 - 1, L"%ls\\projects\\%ls", exe_dir, cli_proj);
                notes_dir[MAX_PATH * 2 - 1] = L'\0';
            }
        }

        if (cli_help) {
            HWND hExist = FindWindowW(L"HopNoteMainClass", NULL);
            if (hExist) {
                PostMessageW(hExist, WM_SHOW_CHEATSHEET, 0, 0);
                OleUninitialize();
                return 0;
            }
            cs_render_init(&g_app.rctx, g_app.theme_id);
            g_app.dark_mode = g_app.rctx.dark_mode;
            update_theme_brushes();
            g_app.hfont_ui = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Meiryo UI");
            g_app.help_standalone = 1;
            show_cheatsheet_window();
            while (GetMessageW(&msg, NULL, 0, 0) > 0) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            cs_render_free(&g_app.rctx);
            if (g_app.hbr_edit_bg) DeleteObject(g_app.hbr_edit_bg);
            if (g_app.hbr_bar_bg)  DeleteObject(g_app.hbr_bar_bg);
            if (g_app.hbr_pad_bg)   DeleteObject(g_app.hbr_pad_bg);
    if (g_app.hbr_pad_hdr)  DeleteObject(g_app.hbr_pad_hdr);
    if (g_app.hbr_pad_body) DeleteObject(g_app.hbr_pad_body);
            if (g_app.hfont_ui)    DeleteObject(g_app.hfont_ui);
            OleUninitialize();
            return 0;
        }

        if (cli_new_ext) {
            int idx;
            cs_store_init(&g_app.store, notes_dir);
            g_app.store.default_ext = def_ext;
            cs_store_reload(&g_app.store);
            if (!cli_title[0]) {
                SYSTEMTIME st;
                GetLocalTime(&st);
                _snwprintf(cli_title, CS_MAX_TITLE - 1, L"%04d-%02d-%02d %02d:%02d:%02d",
                           st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
                cli_title[CS_MAX_TITLE - 1] = L'\0';
            }
            {
                wchar_t init_body[64];
                make_new_page_initial_body(init_body, 64);
                idx = cs_store_create_or_open(&g_app.store, cli_title, init_body);
            }
            if (idx >= 0) {
                if (db_cache_open(&g_app.db, g_app.store.notes_dir)) {
                    db_cache_record_save(&g_app.db, &g_app.store.pages[idx], NULL);
                    db_cache_close(&g_app.db);
                }
                open_page_in_external_editor(idx);
            }
            cs_store_free(&g_app.store);
            OleUninitialize();
            return 0;
        }

        if (!cli_new) {
            HWND hExist = FindWindowW(L"HopNoteMainClass", NULL);
            if (hExist) {
                PostMessageW(hExist, WM_SHOW_MAIN, 0, 0);
                OleUninitialize();
                return 0;
            }
        }

        if (hn_vault_exists(notes_dir)) {
            wchar_t exe_dir[MAX_PATH * 2];
            get_exe_dir(exe_dir, MAX_PATH * 2);
            _snwprintf(notes_dir, MAX_PATH * 2 - 1, L"%ls\\projects\\draft", exe_dir);
            notes_dir[MAX_PATH * 2 - 1] = L'\0';
        }

        reload_ext_plugins();
        cs_store_init(&g_app.store, notes_dir);
        g_app.store.default_ext = def_ext;
        if (cli_new) {
            if (!cli_title[0]) {
                SYSTEMTIME st;
                GetLocalTime(&st);
                _snwprintf(cli_title, CS_MAX_TITLE - 1, L"%04d-%02d-%02d %02d:%02d",
                           st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
                cli_title[CS_MAX_TITLE - 1] = L'\0';
            }
            wcsncpy(g_app.query_text, cli_title, 255);
            g_app.query_text[255] = L'\0';
        }
    }
    cs_store_reload(&g_app.store);
    ensure_help_project();
    if (db_cache_open(&g_app.db, g_app.store.notes_dir))
        db_cache_sync_store(&g_app.db, &g_app.store);
    init_projects_list();

    cs_render_init(&g_app.rctx, g_app.theme_id);
    g_app.rctx.bevel_style = g_app.bevel_style;
    g_app.dark_mode = g_app.rctx.dark_mode;
    update_theme_brushes();

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = main_wnd_proc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON));
    wc.hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON,
                                   GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"HopNoteMainClass";
    RegisterClassExW(&wc);

    g_app.hwnd = CreateWindowExW(
        0, wc.lpszClassName, APP_TITLE,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1120, 740,
        NULL, NULL, hInst, NULL);
    if (!g_app.hwnd) return 1;

    load_project_home_howm();
    refresh_query();
    refresh_tree();
    update_toolbar_labels();
    update_window_title();
    ShowWindow(g_app.hwnd, nCmdShow ? nCmdShow : SW_SHOW);
    UpdateWindow(g_app.hwnd);
    if (g_app.howm_open)
        show_howm_window();
    if (g_app.query_text[0]) {
        wchar_t init_t[CS_MAX_TITLE];
        wcsncpy(init_t, g_app.query_text, CS_MAX_TITLE - 1);
        init_t[CS_MAX_TITLE - 1] = L'\0';
        g_app.query_text[0] = L'\0';
        open_page_by_title(init_t, 1);
    }

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        /* Ctrl+, : Open unified Settings dialog */
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_OEM_COMMA &&
            g_app.hwnd && IsWindowVisible(g_app.hwnd) &&
            (GetKeyState(VK_CONTROL) & 0x8000) &&
            !(GetKeyState(VK_SHIFT) & 0x8000) &&
            !(GetKeyState(VK_MENU) & 0x8000) &&
            GetAncestor(msg.hwnd, GA_ROOT) == g_app.hwnd) {
            open_settings_dialog(g_app.hwnd);
            continue;
        }
        /* Ctrl+Up / Ctrl+Down (and Ctrl+PgUp / Ctrl+PgDn): step to previous/next page in current list */
        if (msg.message == WM_KEYDOWN && g_app.hwnd && IsWindowVisible(g_app.hwnd) &&
            !g_app.ac_open &&
            (msg.wParam == VK_UP || msg.wParam == VK_DOWN || msg.wParam == VK_PRIOR || msg.wParam == VK_NEXT) &&
            (GetKeyState(VK_CONTROL) & 0x8000) &&
            !(GetKeyState(VK_SHIFT) & 0x8000) &&
            !(GetKeyState(VK_MENU) & 0x8000) &&
            GetAncestor(msg.hwnd, GA_ROOT) == g_app.hwnd) {
            navigate_adjacent_page((msg.wParam == VK_UP || msg.wParam == VK_PRIOR) ? -1 : 1);
            continue;
        }
        /* Route WM_MOUSEWHEEL to the pane under the cursor even when focus is on tree/search */
        if (msg.message == WM_MOUSEWHEEL) {
            POINT pt = { (short)LOWORD(msg.lParam), (short)HIWORD(msg.lParam) };
            HWND hw_at = WindowFromPoint(pt);
            if (g_app.h_pad_wnd && IsWindowVisible(g_app.h_pad_wnd) && hw_at == g_app.h_pad_wnd && msg.hwnd != g_app.h_pad_wnd) {
                SendMessageW(g_app.h_pad_wnd, WM_MOUSEWHEEL, msg.wParam, msg.lParam);
                continue;
            }
            if (g_app.hwnd && IsWindowVisible(g_app.hwnd) && hw_at == g_app.hwnd) {
                POINT cpt = pt;
                ScreenToClient(g_app.hwnd, &cpt);
                if ((g_app.on_home && PtInRect(&g_app.rc_grid, cpt)) ||
                    (!g_app.on_home && (PtInRect(&g_app.rc_preview, cpt) ||
                                        PtInRect(&g_app.rc_hops, cpt) ||
                                        PtInRect(&g_app.rc_minical, cpt)))) {
                    SendMessageW(g_app.hwnd, WM_MOUSEWHEEL, msg.wParam, msg.lParam);
                    continue;
                }
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    undo_clear();
    free(g_app.query_idx);
    free(g_app.live_text);
    free(g_app.grep_hits);
    free(g_app.howm_items);
    free(g_app.pad_order);
    cs_hop_result_free(&g_app.hops);
    cs_hit_free(&g_app.grid_hits);
    cs_hit_free(&g_app.prev_hits);
    cs_hit_free(&g_app.imgstrip_hits);
    cs_hit_free(&g_app.attstrip_hits);
    cs_hit_free(&g_app.hops_hits);
    cs_hit_free(&g_app.pad_hits);
    cs_render_free(&g_app.rctx);
    ext_search_shutdown();
    susie_shutdown();
    db_cache_close(&g_app.db);
    cs_store_free(&g_app.store);
    if (g_app.hbr_edit_bg) DeleteObject(g_app.hbr_edit_bg);
    if (g_app.hbr_bar_bg)  DeleteObject(g_app.hbr_bar_bg);
    if (g_app.hbr_pad_bg)   DeleteObject(g_app.hbr_pad_bg);
    if (g_app.hbr_pad_hdr)  DeleteObject(g_app.hbr_pad_hdr);
    if (g_app.hbr_pad_body) DeleteObject(g_app.hbr_pad_body);
    if (g_app.hfont_ui)    DeleteObject(g_app.hfont_ui);
    if (g_app.hfont_edit)  DeleteObject(g_app.hfont_edit);
    if (g_app.h_riched_dll) FreeLibrary(g_app.h_riched_dll);
    OleUninitialize();
    return 0;
}
