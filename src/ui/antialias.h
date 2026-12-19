/* Anti-aliased shapes via GDI+ (a system DLL, loaded at runtime). Falls back
   to plain GDI if gdiplus.dll is unavailable.
   Coordinates are pixel-centre based: pass x + 0.5 for the middle of pixel x. */
#ifndef UI_ANTIALIAS_H
#define UI_ANTIALIAS_H

#include "common.h"

void antialias_init(void);
void antialias_shutdown(void);

void aa_ring(HDC dc, double cx, double cy, double radius, double width, COLORREF color);
void aa_line(HDC dc, double x1, double y1, double x2, double y2, double width, COLORREF color);
void aa_dot(HDC dc, double cx, double cy, double radius, COLORREF color);

#endif
