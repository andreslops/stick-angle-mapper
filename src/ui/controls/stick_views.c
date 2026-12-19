/* The angle dial and the live stick previews, which share one drawing. */
#include "core/config.h"
#include "core/mapper.h"
#include "core/mouse_look.h"
#include "ui/antialias.h"
#include "ui/controls/controls.h"
#include "ui/draw.h"
#include "ui/settings_view.h"
#include "ui/theme.h"

/* `x` and `y` are a stick position, with y pointing up. */
static void draw_stick(HDC dc, RECT rect, double x, double y, COLORREF accent)
{
    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;
    int cx = rect.left + width / 2;
    int cy = rect.top + height / 2;
    int radius = (width < height ? width : height) / 2 - 3;

    double magnitude = hypot(x, y);
    BOOL deflected = magnitude > 0.001;

    fill_rect(dc, &rect, C_BG);
    draw_line(dc, cx - radius, cy, cx + radius + 1, cy, 1, C_LINE);
    draw_line(dc, cx, cy - radius, cx, cy + radius + 1, 1, C_LINE);
    aa_ring(dc, cx + 0.5, cy + 0.5, radius, 1.0, deflected ? accent : C_LINE);

    if (deflected) {
        double tip_x = cx + 0.5 + x * radius;
        double tip_y = cy + 0.5 - y * radius;
        aa_line(dc, cx + 0.5, cy + 0.5, tip_x, tip_y, 2.0, accent);
        aa_dot(dc, tip_x, tip_y, 5.0, accent);
    }
}

/* Handles WM_PAINT for both controls. */
static void paint_stick(HWND hwnd, double x, double y, COLORREF accent)
{
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(hwnd, &paint);
    RECT rect;
    GetClientRect(hwnd, &rect);

    PaintBuffer buffer;
    if (paint_buffer_begin(&buffer, dc, rect)) {
        draw_stick(buffer.dc, rect, x, y, accent);
        paint_buffer_end(&buffer);
    }
    EndPaint(hwnd, &paint);
}

static void store_create_parameter(HWND hwnd, LPARAM lparam)
{
    const CREATESTRUCTW *create = (const CREATESTRUCTW *)lparam;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)create->lpCreateParams);
}

/* Points the macro's angle at the mouse position. */
static void set_angle_from_cursor(HWND hwnd, int macro, LPARAM lparam)
{
    RECT rect;
    GetClientRect(hwnd, &rect);

    double dx = GET_X_LPARAM(lparam) - (rect.right - rect.left) / 2.0;
    double dy = (rect.bottom - rect.top) / 2.0 - GET_Y_LPARAM(lparam);
    if (fabs(dx) <= 0.5 && fabs(dy) <= 0.5)
        return;     /* dead centre has no direction */

    double angle = atan2(dy, dx) * 180.0 / M_PI;
    if (angle < 0.0) angle += 360.0;
    settings_view_set_macro_angle(macro, angle);
}

LRESULT CALLBACK angle_dial_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    int macro = (int)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
        case WM_CREATE:
            store_create_parameter(hwnd, lparam);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_LBUTTONDOWN:
            SetFocus(hwnd);
            SetCapture(hwnd);
            if (GetCapture() == hwnd)
                set_angle_from_cursor(hwnd, macro, lparam);
            return 0;

        case WM_MOUSEMOVE:
            if (GetCapture() == hwnd && (wparam & MK_LBUTTON))
                set_angle_from_cursor(hwnd, macro, lparam);
            return 0;

        case WM_LBUTTONUP:
            if (GetCapture() == hwnd) ReleaseCapture();
            return 0;

        case WM_PAINT: {
            double radians = config_get().macros[macro].angle_deg * M_PI / 180.0;
            paint_stick(hwnd, cos(radians), sin(radians), C_BLUE);
            return 0;
        }
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

LRESULT CALLBACK stick_preview_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
        case WM_CREATE:
            store_create_parameter(hwnd, lparam);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT:
            if (GetWindowLongPtrW(hwnd, GWLP_USERDATA) == PREVIEW_LEFT_STICK) {
                LeftStickState left = mapper_left_stick();
                paint_stick(hwnd, left.x, left.y, C_BLUE);
            } else {
                MouseLookState right = mouse_look_peek();
                paint_stick(hwnd, right.x, right.y, C_RED);
            }
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}
