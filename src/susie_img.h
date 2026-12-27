#ifndef HOPNOTE_SUSIE_IMG_H
#define HOPNOTE_SUSIE_IMG_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* Scan exe_dir, exe_dir\susie, and optional extra_dir for 64-bit Susie plugins (*.sph) */
void    susie_init(const wchar_t *exe_dir, const wchar_t *extra_dir);
void    susie_shutdown(void);
int     susie_plugin_count(void);

/* Returns 1 if any loaded Susie plugin claims this extension (e.g. L".pic", L".psd") */
int     susie_is_ext_supported(const wchar_t *ext);

/* Decode image file via loaded Susie plugins into a 32-bit top-down HBITMAP scaled to max_w x max_h */
HBITMAP susie_load_image_hbitmap(const wchar_t *full_path, int max_w, int max_h, int *out_w, int *out_h);

#endif /* HOPNOTE_SUSIE_IMG_H */
