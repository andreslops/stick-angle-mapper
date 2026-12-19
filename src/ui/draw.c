#include "ui/draw.h"
#include "ui/theme.h"

RECT make_rect(int left, int top, int right, int bottom)
{
    RECT rect = { left, top, right, bottom };
    return rect;
}

COLORREF mix_color(COLORREF a, COLORREF b, double t)
{
    return RGB((int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t + 0.5),
               (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t + 0.5),
               (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t + 0.5));
}

void fill_rect(HDC dc, const RECT *rect, COLORREF color)
{
    SetDCBrushColor(dc, color);
    FillRect(dc, rect, (HBRUSH)GetStockObject(DC_BRUSH));
}

void draw_box(HDC dc, RECT rect, COLORREF fill, COLORREF border)
{
    if (fill != NOCLR)
        fill_rect(dc, &rect, fill);
    if (border != NOCLR) {
        SetDCBrushColor(dc, border);
        FrameRect(dc, &rect, (HBRUSH)GetStockObject(DC_BRUSH));
    }
}

void draw_line(HDC dc, int x1, int y1, int x2, int y2, int width, COLORREF color)
{
    HPEN pen = CreatePen(PS_SOLID, width, color);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2);
    SelectObject(dc, old_pen);
    DeleteObject(pen);
}

void draw_ring(HDC dc, int cx, int cy, int radius, int width, COLORREF color)
{
    HPEN pen = CreatePen(PS_SOLID, width, color);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    HGDIOBJ old_brush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Ellipse(dc, cx - radius, cy - radius, cx + radius + 1, cy + radius + 1);
    SelectObject(dc, old_pen);
    SelectObject(dc, old_brush);
    DeleteObject(pen);
}

void draw_dot(HDC dc, int cx, int cy, int radius, COLORREF color)
{
    HGDIOBJ old_pen = SelectObject(dc, GetStockObject(NULL_PEN));
    HGDIOBJ old_brush = SelectObject(dc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc, color);
    Ellipse(dc, cx - radius, cy - radius, cx + radius + 1, cy + radius + 1);
    SelectObject(dc, old_pen);
    SelectObject(dc, old_brush);
}

void draw_text(HDC dc, HFONT font, COLORREF color, const wchar_t *text,
               RECT rect, UINT format, int spacing)
{
    SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    SetTextCharacterExtra(dc, spacing);
    DrawTextW(dc, text, -1, &rect, format | DT_NOPREFIX);
    SetTextCharacterExtra(dc, 0);
}

BOOL paint_buffer_begin(PaintBuffer *buffer, HDC target, RECT area)
{
    buffer->target = target;
    buffer->x = area.left;
    buffer->y = area.top;
    buffer->width = area.right - area.left;
    buffer->height = area.bottom - area.top;
    if (buffer->width <= 0 || buffer->height <= 0) return FALSE;

    buffer->dc = CreateCompatibleDC(target);
    buffer->bitmap = CreateCompatibleBitmap(target, buffer->width, buffer->height);
    buffer->old_bitmap = (HBITMAP)SelectObject(buffer->dc, buffer->bitmap);
    SetViewportOrgEx(buffer->dc, -buffer->x, -buffer->y, NULL);
    return TRUE;
}

void paint_buffer_end(PaintBuffer *buffer)
{
    BitBlt(buffer->target, buffer->x, buffer->y, buffer->width, buffer->height,
           buffer->dc, buffer->x, buffer->y, SRCCOPY);
    SelectObject(buffer->dc, buffer->old_bitmap);
    DeleteObject(buffer->bitmap);
    DeleteDC(buffer->dc);
}
