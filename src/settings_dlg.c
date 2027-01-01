#include "settings_dlg.h"
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <stdio.h>
#include <string.h>

#define SD_TR(ja, en) (st->cfg->ui_lang ? (en) : (ja))

enum {
    ID_SD_TAB          = 3001,
    ID_SD_LANG         = 3010,
    ID_SD_EXT          = 3011,
    ID_SD_THEME        = 3012,
    ID_SD_BEVEL        = 3013,
    ID_SD_SRCH_CREATE  = 3014,
    ID_SD_TRAY_MIN     = 3015,
    ID_SD_SHOW_TREE    = 3016,
    ID_SD_SHOW_RBAR    = 3017,

    ID_SD_ED_EDITOR    = 3020,
    ID_SD_BR_EDITOR    = 3021,
    ID_SD_CL_EDITOR    = 3022,
    ID_SD_ED_FILER     = 3023,
    ID_SD_BR_FILER     = 3024,
    ID_SD_CL_FILER     = 3025,
    ID_SD_ED_VIEWER    = 3026,
    ID_SD_BR_VIEWER    = 3027,
    ID_SD_CL_VIEWER    = 3028,
    ID_SD_ED_SUSIE     = 3029,
    ID_SD_BR_SUSIE     = 3030,
    ID_SD_CL_SUSIE     = 3031,
    ID_SD_ED_DLL       = 3032,
    ID_SD_BR_DLL       = 3033,
    ID_SD_CL_DLL       = 3034,
    ID_SD_CHK_EXT      = 3035,

    ID_SD_HK_SCRAP     = 3040,
    ID_SD_HK_PAD       = 3041,
    ID_SD_HK_HELP      = 3042,
    ID_SD_HK_SNIP      = 3043,
    ID_SD_HK_RESET     = 3044
};

#define SD_MAX_PAGE_CTRLS 24

typedef struct SettingsDlgState {
    HopNoteSettings      *cfg;
    const wchar_t *const *theme_names;
    int                   theme_count;
    HopNoteCheckExtFn     on_check_ext;
    int                   accepted;
    int                   done;
    int                   cur_tab;
    HFONT                 hfont;
    HWND                  h_tab;
    HWND                  page_ctrls[3][SD_MAX_PAGE_CTRLS];
    int                   page_cnt[3];
} SettingsDlgState;

static void sd_add_ctrl(SettingsDlgState *st, int page, HWND h)
{
    if (!h) return;
    SendMessageW(h, WM_SETFONT, (WPARAM)st->hfont, TRUE);
    if (page >= 0 && page < 3 && st->page_cnt[page] < SD_MAX_PAGE_CTRLS) {
        st->page_ctrls[page][st->page_cnt[page]++] = h;
    }
}

static void sd_switch_tab(SettingsDlgState *st, int tab)
{
    int p, i;
    if (tab < 0 || tab >= 3) tab = 0;
    st->cur_tab = tab;
    for (p = 0; p < 3; p++) {
        int show = (p == tab) ? SW_SHOW : SW_HIDE;
        for (i = 0; i < st->page_cnt[p]; i++)
            ShowWindow(st->page_ctrls[p][i], show);
    }
}

static void sd_browse_exe(HWND hwnd, int edit_id, const wchar_t *title)
{
    OPENFILENAMEW ofn;
    wchar_t path[MAX_PATH * 2] = L"";
    GetDlgItemTextW(hwnd, edit_id, path, MAX_PATH * 2);
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"Programs (*.exe;*.bat;*.cmd)\0*.exe;*.bat;*.cmd\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH * 2;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        SetDlgItemTextW(hwnd, edit_id, path);
    }
}

static void sd_browse_folder(HWND hwnd, int edit_id, const wchar_t *title)
{
    BROWSEINFOW bi;
    PIDLIST_ABSOLUTE pidl;
    wchar_t dir[MAX_PATH * 2] = L"";
    memset(&bi, 0, sizeof(bi));
    bi.hwndOwner = hwnd;
    bi.lpszTitle = title;
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    pidl = SHBrowseForFolderW(&bi);
    if (pidl) {
        if (SHGetPathFromIDListW(pidl, dir) && dir[0])
            SetDlgItemTextW(hwnd, edit_id, dir);
        CoTaskMemFree(pidl);
    }
}

static void sd_save_from_ui(HWND hwnd, SettingsDlgState *st)
{
    HopNoteSettings *c = st->cfg;
    int sel;

    sel = (int)SendDlgItemMessageW(hwnd, ID_SD_LANG, CB_GETCURSEL, 0, 0);
    if (sel >= 0 && sel <= 1) c->ui_lang = sel;

    sel = (int)SendDlgItemMessageW(hwnd, ID_SD_EXT, CB_GETCURSEL, 0, 0);
    if (sel >= 0 && sel <= 2) c->default_ext = sel;

    sel = (int)SendDlgItemMessageW(hwnd, ID_SD_THEME, CB_GETCURSEL, 0, 0);
    if (sel >= 0 && sel < st->theme_count) c->theme_id = sel;

    c->bevel_style         = (IsDlgButtonChecked(hwnd, ID_SD_BEVEL)       == BST_CHECKED) ? 1 : 0;
    c->search_enter_create = (IsDlgButtonChecked(hwnd, ID_SD_SRCH_CREATE) == BST_CHECKED) ? 1 : 0;
    c->tray_minimize       = (IsDlgButtonChecked(hwnd, ID_SD_TRAY_MIN)    == BST_CHECKED) ? 1 : 0;
    c->show_tree           = (IsDlgButtonChecked(hwnd, ID_SD_SHOW_TREE)   == BST_CHECKED) ? 1 : 0;
    c->show_right_sidebar  = (IsDlgButtonChecked(hwnd, ID_SD_SHOW_RBAR)   == BST_CHECKED) ? 1 : 0;

    GetDlgItemTextW(hwnd, ID_SD_ED_EDITOR, c->ext_editor, MAX_PATH * 2);
    GetDlgItemTextW(hwnd, ID_SD_ED_FILER,  c->ext_filer,  MAX_PATH * 2);
    GetDlgItemTextW(hwnd, ID_SD_ED_VIEWER, c->ext_viewer, MAX_PATH * 2);
    GetDlgItemTextW(hwnd, ID_SD_ED_SUSIE,  c->susie_dir,  MAX_PATH * 2);
    GetDlgItemTextW(hwnd, ID_SD_ED_DLL,    c->dll_dir,    MAX_PATH * 2);

    GetDlgItemTextW(hwnd, ID_SD_HK_SCRAP, c->hk_scrap, 32);
    GetDlgItemTextW(hwnd, ID_SD_HK_PAD,   c->hk_pad,   32);
    GetDlgItemTextW(hwnd, ID_SD_HK_HELP,  c->hk_help,  32);
    GetDlgItemTextW(hwnd, ID_SD_HK_SNIP,  c->hk_snip,  32);
}

static LRESULT CALLBACK settings_dlg_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    SettingsDlgState *st = (SettingsDlgState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW *cs = (CREATESTRUCTW *)lParam;
        HINSTANCE hi = cs->hInstance;
        TCITEMW tci;
        HWND h;
        int i, y;

        st = (SettingsDlgState *)cs->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)st);

        st->hfont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Meiryo UI");

        st->h_tab = CreateWindowExW(0, WC_TABCONTROLW, L"",
                                    WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                                    10, 10, 540, 355, hwnd, (HMENU)ID_SD_TAB, hi, NULL);
        SendMessageW(st->h_tab, WM_SETFONT, (WPARAM)st->hfont, TRUE);

        memset(&tci, 0, sizeof(tci));
        tci.mask = TCIF_TEXT;
        tci.pszText = (LPWSTR)SD_TR(L"\u5168\u822C\u30FB\u8868\u793A", L"General & View");
        TabCtrl_InsertItem(st->h_tab, 0, &tci);
        tci.pszText = (LPWSTR)SD_TR(L"\u5916\u90E8\u30C4\u30FC\u30EB\u30FB\u30D7\u30E9\u30B0\u30A4\u30F3", L"External Tools & Plugins");
        TabCtrl_InsertItem(st->h_tab, 1, &tci);
        tci.pszText = (LPWSTR)SD_TR(L"\u30DB\u30C3\u30C8\u30AD\u30FC", L"Hotkeys");
        TabCtrl_InsertItem(st->h_tab, 2, &tci);

        /* ---- Tab 0: General & View ---- */
        y = 52;
        h = CreateWindowW(L"STATIC", SD_TR(L"\u8A00\u8A9E / Language:", L"Language:"),
                          WS_CHILD, 28, y + 3, 170, 20, hwnd, NULL, hi, NULL);
        sd_add_ctrl(st, 0, h);
        h = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                          206, y, 220, 120, hwnd, (HMENU)ID_SD_LANG, hi, NULL);
        sd_add_ctrl(st, 0, h);
        SendMessageW(h, CB_ADDSTRING, 0, (LPARAM)L"\u65E5\u672C\u8A9E (Japanese)");
        SendMessageW(h, CB_ADDSTRING, 0, (LPARAM)L"English");
        SendMessageW(h, CB_SETCURSEL, (WPARAM)(st->cfg->ui_lang ? 1 : 0), 0);

        y += 34;
        h = CreateWindowW(L"STATIC", SD_TR(L"\u65B0\u898F\u30DA\u30FC\u30B8\u306E\u4FDD\u5B58\u5F62\u5F0F:", L"Default File Format:"),
                          WS_CHILD, 28, y + 3, 170, 20, hwnd, NULL, hi, NULL);
        sd_add_ctrl(st, 0, h);
        h = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                          206, y, 220, 120, hwnd, (HMENU)ID_SD_EXT, hi, NULL);
        sd_add_ctrl(st, 0, h);
        SendMessageW(h, CB_ADDSTRING, 0, (LPARAM)L".md (Markdown)");
        SendMessageW(h, CB_ADDSTRING, 0, (LPARAM)L".sb (Scrapbox / Cosense)");
        SendMessageW(h, CB_ADDSTRING, 0, (LPARAM)SD_TR(L".txt (\u30C6\u30AD\u30B9\u30C8)", L".txt (Plain Text)"));
        SendMessageW(h, CB_SETCURSEL, (WPARAM)st->cfg->default_ext, 0);

        y += 34;
        h = CreateWindowW(L"STATIC", SD_TR(L"\u30C6\u30FC\u30DE:", L"Theme:"),
                          WS_CHILD, 28, y + 3, 170, 20, hwnd, NULL, hi, NULL);
        sd_add_ctrl(st, 0, h);
        h = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                          206, y, 220, 180, hwnd, (HMENU)ID_SD_THEME, hi, NULL);
        sd_add_ctrl(st, 0, h);
        for (i = 0; i < st->theme_count; i++)
            SendMessageW(h, CB_ADDSTRING, 0, (LPARAM)st->theme_names[i]);
        SendMessageW(h, CB_SETCURSEL, (WPARAM)st->cfg->theme_id, 0);

        y += 42;
        h = CreateWindowW(L"BUTTON", SD_TR(L"\u691C\u7D22\u3067\u4E00\u81F4\u306A\u3057\u6642\u306B Enter \u3067\u65B0\u898F\u30DA\u30FC\u30B8\u3092\u4F5C\u6210", L"Create New Page on Search Enter (No Match)"),
                          WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 28, y, 480, 22, hwnd, (HMENU)ID_SD_SRCH_CREATE, hi, NULL);
        sd_add_ctrl(st, 0, h);
        CheckDlgButton(hwnd, ID_SD_SRCH_CREATE, st->cfg->search_enter_create ? BST_CHECKED : BST_UNCHECKED);

        y += 28;
        h = CreateWindowW(L"BUTTON", SD_TR(L"\u00D7\u30DC\u30BF\u30F3\u3067\u30BF\u30B9\u30AF\u30C8\u30EC\u30A4\u306B\u683C\u7D0D", L"Minimize to Tray on Close"),
                          WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 28, y, 480, 22, hwnd, (HMENU)ID_SD_TRAY_MIN, hi, NULL);
        sd_add_ctrl(st, 0, h);
        CheckDlgButton(hwnd, ID_SD_TRAY_MIN, st->cfg->tray_minimize ? BST_CHECKED : BST_UNCHECKED);

        y += 28;
        h = CreateWindowW(L"BUTTON", SD_TR(L"\u30C4\u30EA\u30FC\u30DA\u30A4\u30F3\u3092\u8868\u793A", L"Show Tree Pane"),
                          WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 28, y, 480, 22, hwnd, (HMENU)ID_SD_SHOW_TREE, hi, NULL);
        sd_add_ctrl(st, 0, h);
        CheckDlgButton(hwnd, ID_SD_SHOW_TREE, st->cfg->show_tree ? BST_CHECKED : BST_UNCHECKED);

        y += 28;
        h = CreateWindowW(L"BUTTON", SD_TR(L"\u53F3\u30B5\u30A4\u30C9\u30D0\u30FC\u3092\u8868\u793A (\u30AB\u30EC\u30F3\u30C0\u30FC\uFF0B2\u30DB\u30C3\u30D7)", L"Show Right Sidebar (Calendar + 2-Hop)"),
                          WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 28, y, 480, 22, hwnd, (HMENU)ID_SD_SHOW_RBAR, hi, NULL);
        sd_add_ctrl(st, 0, h);
        CheckDlgButton(hwnd, ID_SD_SHOW_RBAR, st->cfg->show_right_sidebar ? BST_CHECKED : BST_UNCHECKED);

        y += 28;
        h = CreateWindowW(L"BUTTON", SD_TR(L"90\u5E74\u4EE3 3D \u30D9\u30D9\u30EB\u8868\u793A", L"90s 3D Bevel Style"),
                          WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 28, y, 480, 22, hwnd, (HMENU)ID_SD_BEVEL, hi, NULL);
        sd_add_ctrl(st, 0, h);
        CheckDlgButton(hwnd, ID_SD_BEVEL, st->cfg->bevel_style ? BST_CHECKED : BST_UNCHECKED);

        /* ---- Tab 1: External Tools & Plugins ---- */
        {
            const wchar_t *labels[5] = {
                SD_TR(L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF:", L"External Editor:"),
                SD_TR(L"\u5916\u90E8\u30D5\u30A1\u30A4\u30E9\u30FC:", L"External Filer:"),
                SD_TR(L"\u5916\u90E8\u753B\u50CF\u30D3\u30E5\u30FC\u30A2:", L"External Image Viewer:"),
                SD_TR(L"Susie \u30D7\u30E9\u30B0\u30A4\u30F3 (*.sph):", L"Susie Plugin Dir (*.sph):"),
                SD_TR(L"\u5916\u90E8 DLL (onigmo/migemo):", L"External DLL Dir:")
            };
            const wchar_t *vals[5] = {
                st->cfg->ext_editor, st->cfg->ext_filer, st->cfg->ext_viewer,
                st->cfg->susie_dir, st->cfg->dll_dir
            };
            const int ed_ids[5] = { ID_SD_ED_EDITOR, ID_SD_ED_FILER, ID_SD_ED_VIEWER, ID_SD_ED_SUSIE, ID_SD_ED_DLL };
            const int br_ids[5] = { ID_SD_BR_EDITOR, ID_SD_BR_FILER, ID_SD_BR_VIEWER, ID_SD_BR_SUSIE, ID_SD_BR_DLL };
            const int cl_ids[5] = { ID_SD_CL_EDITOR, ID_SD_CL_FILER, ID_SD_CL_VIEWER, ID_SD_CL_SUSIE, ID_SD_CL_DLL };

            y = 50;
            for (i = 0; i < 5; i++) {
                h = CreateWindowW(L"STATIC", labels[i], WS_CHILD, 24, y, 220, 18, hwnd, NULL, hi, NULL);
                sd_add_ctrl(st, 1, h);
                h = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", vals[i],
                                    WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL,
                                    24, y + 19, 368, 23, hwnd, (HMENU)(INT_PTR)ed_ids[i], hi, NULL);
                sd_add_ctrl(st, 1, h);
                h = CreateWindowW(L"BUTTON", SD_TR(L"\u53C2\u7167...", L"Browse..."),
                                  WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                                  398, y + 18, 68, 24, hwnd, (HMENU)(INT_PTR)br_ids[i], hi, NULL);
                sd_add_ctrl(st, 1, h);
                h = CreateWindowW(L"BUTTON", SD_TR(L"\u30AF\u30EA\u30A2", L"Clear"),
                                  WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                                  470, y + 18, 60, 24, hwnd, (HMENU)(INT_PTR)cl_ids[i], hi, NULL);
                sd_add_ctrl(st, 1, h);
                y += 50;
            }
            h = CreateWindowW(L"BUTTON", SD_TR(L"\u30D7\u30E9\u30B0\u30A4\u30F3\u30FBDLL \u8AAD\u8FBC\u72B6\u614B\u3092\u78BA\u8A8D...", L"Check Loaded Plugins / DLLs..."),
                              WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                              24, y + 6, 240, 26, hwnd, (HMENU)ID_SD_CHK_EXT, hi, NULL);
            sd_add_ctrl(st, 1, h);
        }

        /* ---- Tab 2: Global Hotkeys ---- */
        {
            const wchar_t *hlabels[4] = {
                SD_TR(L"\u30AF\u30EA\u30C3\u30D7\u30DC\u30FC\u30C9\u5373\u30B9\u30AF\u30E9\u30C3\u30D7:", L"Quick Clipboard Scrap:"),
                SD_TR(L"\u7D19\u675F\u4ED8\u7B8B:", L"Sticky Pad:"),
                SD_TR(L"\u8A18\u6CD5\u30C1\u30FC\u30C8\u30B7\u30FC\u30C8:", L"Syntax Cheatsheet:"),
                SD_TR(L"\u5B9A\u578B\u6587\u30B9\u30CB\u30DA\u30C3\u30C8\u767A\u884C:", L"Insert Snippet:")
            };
            const wchar_t *hvals[4] = {
                st->cfg->hk_scrap, st->cfg->hk_pad, st->cfg->hk_help, st->cfg->hk_snip
            };
            const int hids[4] = { ID_SD_HK_SCRAP, ID_SD_HK_PAD, ID_SD_HK_HELP, ID_SD_HK_SNIP };

            y = 54;
            for (i = 0; i < 4; i++) {
                h = CreateWindowW(L"STATIC", hlabels[i], WS_CHILD, 28, y + 3, 210, 20, hwnd, NULL, hi, NULL);
                sd_add_ctrl(st, 2, h);
                h = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", hvals[i],
                                    WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL,
                                    246, y, 190, 23, hwnd, (HMENU)(INT_PTR)hids[i], hi, NULL);
                sd_add_ctrl(st, 2, h);
                y += 36;
            }
            h = CreateWindowW(L"STATIC",
                              SD_TR(L"\u66F8\u5F0F\u4F8B: Ctrl+Alt+V / Ctrl+Shift+S / Win+Alt+H\u3000\u203B\u7A7A\u6B04\u3067\u7121\u52B9\u5316",
                                    L"Format: Ctrl+Alt+V / Ctrl+Shift+S / Win+Alt+H  (Leave blank to disable)"),
                              WS_CHILD, 28, y + 8, 500, 22, hwnd, NULL, hi, NULL);
            sd_add_ctrl(st, 2, h);
            h = CreateWindowW(L"BUTTON", SD_TR(L"\u65E2\u5B9A\u5024\u306B\u623B\u3059", L"Reset Defaults"),
                              WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
                              28, y + 40, 140, 26, hwnd, (HMENU)ID_SD_HK_RESET, hi, NULL);
            sd_add_ctrl(st, 2, h);
        }

        /* Bottom OK / Cancel */
        h = CreateWindowW(L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                          362, 376, 90, 28, hwnd, (HMENU)IDOK, hi, NULL);
        SendMessageW(h, WM_SETFONT, (WPARAM)st->hfont, TRUE);
        h = CreateWindowW(L"BUTTON", SD_TR(L"\u30AD\u30E3\u30F3\u30BB\u30EB", L"Cancel"),
                          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                          460, 376, 90, 28, hwnd, (HMENU)IDCANCEL, hi, NULL);
        SendMessageW(h, WM_SETFONT, (WPARAM)st->hfont, TRUE);

        sd_switch_tab(st, 0);
        return 0;
    }

    case WM_NOTIFY: {
        NMHDR *nm = (NMHDR *)lParam;
        if (st && nm && nm->idFrom == ID_SD_TAB && nm->code == TCN_SELCHANGE) {
            int sel = TabCtrl_GetCurSel(st->h_tab);
            sd_switch_tab(st, sel);
        }
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (!st) break;
        switch (id) {
        case ID_SD_BR_EDITOR: sd_browse_exe(hwnd, ID_SD_ED_EDITOR, SD_TR(L"\u5916\u90E8\u30A8\u30C7\u30A3\u30BF\u3092\u9078\u629E", L"Select External Editor")); return 0;
        case ID_SD_CL_EDITOR: SetDlgItemTextW(hwnd, ID_SD_ED_EDITOR, L""); return 0;
        case ID_SD_BR_FILER:  sd_browse_exe(hwnd, ID_SD_ED_FILER,  SD_TR(L"\u5916\u90E8\u30D5\u30A1\u30A4\u30E9\u30FC\u3092\u9078\u629E", L"Select External Filer")); return 0;
        case ID_SD_CL_FILER:  SetDlgItemTextW(hwnd, ID_SD_ED_FILER,  L""); return 0;
        case ID_SD_BR_VIEWER: sd_browse_exe(hwnd, ID_SD_ED_VIEWER, SD_TR(L"\u5916\u90E8\u753B\u50CF\u30D3\u30E5\u30FC\u30A2\u3092\u9078\u629E", L"Select External Viewer")); return 0;
        case ID_SD_CL_VIEWER: SetDlgItemTextW(hwnd, ID_SD_ED_VIEWER, L""); return 0;
        case ID_SD_BR_SUSIE:  sd_browse_folder(hwnd, ID_SD_ED_SUSIE, SD_TR(L"Susie \u30D7\u30E9\u30B0\u30A4\u30F3\u30D5\u30A9\u30EB\u30C0\u3092\u9078\u629E", L"Select Susie Plugin Folder")); return 0;
        case ID_SD_CL_SUSIE:  SetDlgItemTextW(hwnd, ID_SD_ED_SUSIE, L""); return 0;
        case ID_SD_BR_DLL:    sd_browse_folder(hwnd, ID_SD_ED_DLL,   SD_TR(L"\u5916\u90E8 DLL \u30D5\u30A9\u30EB\u30C0\u3092\u9078\u629E", L"Select External DLL Folder")); return 0;
        case ID_SD_CL_DLL:    SetDlgItemTextW(hwnd, ID_SD_ED_DLL,   L""); return 0;
        case ID_SD_CHK_EXT:
            if (st->on_check_ext) st->on_check_ext(hwnd);
            return 0;
        case ID_SD_HK_RESET:
            SetDlgItemTextW(hwnd, ID_SD_HK_SCRAP, L"Ctrl+Alt+V");
            SetDlgItemTextW(hwnd, ID_SD_HK_PAD,   L"Ctrl+Alt+S");
            SetDlgItemTextW(hwnd, ID_SD_HK_HELP,  L"Ctrl+Alt+H");
            SetDlgItemTextW(hwnd, ID_SD_HK_SNIP,  L"Ctrl+Alt+I");
            return 0;
        case IDOK:
            sd_save_from_ui(hwnd, st);
            st->accepted = 1;
            st->done = 1;
            DestroyWindow(hwnd);
            return 0;
        case IDCANCEL:
            st->accepted = 0;
            st->done = 1;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }

    case WM_CLOSE:
        if (st) {
            st->accepted = 0;
            st->done = 1;
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (st && st->hfont) {
            DeleteObject(st->hfont);
            st->hfont = NULL;
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int hopnote_show_settings_dialog(HWND owner, HopNoteSettings *cfg,
                                 const wchar_t *const *theme_names, int theme_count,
                                 HopNoteCheckExtFn on_check_ext)
{
    static int cls_reg = 0;
    HINSTANCE hi = GetModuleHandleW(NULL);
    SettingsDlgState st;
    RECT pr, wr;
    int ww = 576, wh = 452;
    int wx = CW_USEDEFAULT, wy = CW_USEDEFAULT;
    HWND hdlg;
    MSG msg;

    if (!cfg) return 0;

    if (!cls_reg) {
        WNDCLASSW wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc   = settings_dlg_proc;
        wc.hInstance     = hi;
        wc.hCursor       = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"HopNoteSettingsDlgCls";
        RegisterClassW(&wc);
        cls_reg = 1;
    }

    memset(&st, 0, sizeof(st));
    st.cfg = cfg;
    st.theme_names = theme_names;
    st.theme_count = theme_count;
    st.on_check_ext = on_check_ext;

    if (owner && GetWindowRect(owner, &pr)) {
        wx = pr.left + ((pr.right - pr.left) - ww) / 2;
        wy = pr.top + ((pr.bottom - pr.top) - wh) / 2;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wr, 0);
        if (wx < wr.left) wx = wr.left;
        if (wy < wr.top) wy = wr.top;
        if (wx + ww > wr.right) wx = wr.right - ww;
        if (wy + wh > wr.bottom) wy = wr.bottom - wh;
    }

    hdlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"HopNoteSettingsDlgCls",
                           cfg->ui_lang ? L"HopNote Settings" : L"HopNote \u8A2D\u5B9A",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                           wx, wy, ww, wh, owner, NULL, hi, &st);
    if (!hdlg) return 0;

    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(hdlg, SW_SHOW);
    UpdateWindow(hdlg);

    while (!st.done && IsWindow(hdlg) && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            SendMessageW(hdlg, WM_COMMAND, IDCANCEL, 0);
            continue;
        }
        if (!IsDialogMessageW(hdlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (owner) {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
    }
    return st.accepted;
}
