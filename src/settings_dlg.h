#ifndef HOPNOTE_SETTINGS_DLG_H
#define HOPNOTE_SETTINGS_DLG_H

#include <windows.h>

typedef struct HopNoteSettings {
    /* Tab 0: General & View */
    int     ui_lang;             /* 0=JA, 1=EN */
    int     default_ext;         /* 0=.md, 1=.sb, 2=.txt */
    int     theme_id;            /* 0..theme_count-1 */
    int     bevel_style;         /* 0/1 */
    int     search_enter_create; /* 0/1 */
    int     tray_minimize;       /* 0/1 */
    int     show_tree;           /* 0/1 */
    int     show_right_sidebar;  /* 0/1 */

    /* Tab 1: External Apps & Plugins */
    wchar_t ext_editor[MAX_PATH * 2];
    wchar_t ext_filer[MAX_PATH * 2];
    wchar_t ext_viewer[MAX_PATH * 2];
    wchar_t susie_dir[MAX_PATH * 2];
    wchar_t dll_dir[MAX_PATH * 2];

    /* Tab 2: Global Hotkeys */
    wchar_t hk_scrap[32];
    wchar_t hk_pad[32];
    wchar_t hk_help[32];
    wchar_t hk_snip[32];
} HopNoteSettings;

typedef void (*HopNoteCheckExtFn)(HWND owner);

/* Returns 1 if user clicked OK (cfg updated), 0 if cancelled */
int hopnote_show_settings_dialog(HWND owner, HopNoteSettings *cfg,
                                 const wchar_t *const *theme_names, int theme_count,
                                 HopNoteCheckExtFn on_check_ext);

#endif /* HOPNOTE_SETTINGS_DLG_H */
