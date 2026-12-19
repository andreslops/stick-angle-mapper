/* Plain GDI drawing primitives and flicker-free double buffering. */
#ifndef UI_DRAW_H
#define UI_DRAW_H

#include "common.h"

RECT make_rect(int left, int top, int right, int bottom);

/* Blends from `a` (t = 0) towards `b` (t = 1). */
COLORREF mix_color(COLORREF a, COLORREF b, double t);

void fill_rect(HDC dc, const RECT *rect, COLORREF color);

/* Square box with an optional 1px border. Pass NOCLR to skip either part. */
void draw_box(HDC dc, RECT rect, COLORREF fill, COLORREF border);

void draw_line(HDC dc, int x1, int y1, int x2, int y2, int width, COLORREF color);
void draw_ring(HDC dc, int cx, int cy, int radius, int width, COLORREF color);
void draw_dot(HDC dc, int cx, int cy, int radius, COLORREF color);

/* `format` takes DrawText flags; `spacing` adds pixels between characters. */
void draw_text(HDC dc, HFONT font, COLORREF color, const wchar_t *text,
               RECT rect, UINT format, int spacing);

/* Off-screen buffer covering just the area being painted. */
typedef struct PaintBuffer {
    HDC dc;                 /* draw here, using normal window coordinates */
    HDC target;
    HBITMAP bitmap, old_bitmap;
    int x, y, width, height;
} PaintBuffer;

/* Returns FALSE (nothing to end) if the area is empty. */
BOOL paint_buffer_begin(PaintBuffer *buffer, HDC target, RECT area);
void paint_buffer_end(PaintBuffer *buffer);     /* copies to the target */

#endif
