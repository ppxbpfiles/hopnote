#ifndef HOPNOTE_MATH_RENDER_H
#define HOPNOTE_MATH_RENDER_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef struct MathBox {
    int width;
    int ascent;
    int descent;
} MathBox;

/* Measure a LaTeX math expression without drawing.
 * display_mode: 1 for block ($$...$$), 0 for inline ($...$ / [$ ...]) */
MathBox math_measure(HDC hdc, const wchar_t *tex, int len, int base_px, int display_mode);

/* Render a LaTeX math expression with its baseline at (x, baseline_y).
 * Returns measured box dimensions. */
MathBox math_draw(HDC hdc, const wchar_t *tex, int len, int x, int baseline_y,
                  int base_px, int display_mode, COLORREF color);

/* Free cached GDI math fonts (call on exit) */
void math_render_cleanup(void);

#endif /* HOPNOTE_MATH_RENDER_H */
