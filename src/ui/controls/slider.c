/* Flat horizontal slider. Its position is kept in GWLP_USERDATA. */
#include "core/config.h"
#include "core/util.h"
#include "ui/controls/controls.h"
#include "ui/draw.h"
#include "ui/theme.h"

#define POS_MIN     ((int)(SENSITIVITY_MIN * SLIDER_UNITS_PER_SENSITIVITY))
#define POS_MAX     ((int)(SENSITIVITY_MAX * SLIDER_UNITS_PER_SENSITIVITY))
#define POS_DEFAULT ((int)(SENSITIVITY_DEFAULT * SLIDER_UNITS_PER_SENSITIVITY))

#define TRACK_PADDING 6     /* space left and right of the track */

static int get_position(HWND hwnd)
{
    return (int)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
}

/* Returns TRUE if the position changed. */
static BOOL set_position(HWND hwnd, int position)
{
    if (position == get_position(hwnd)) return FALSE;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, position);
    InvalidateRect(hwnd, NULL, FALSE);
    return TRUE;
}

static int clamp_position(int position)
{
    if (position < POS_MIN) return POS_MIN;
    if (position > POS_MAX) return POS_MAX;
    return position;
}

static void drag_to(HWND hwnd, LPARAM lparam)
{
    RECT rect;
    GetClientRect(hwnd, &rect);

    double fraction = (GET_X_LPARAM(lparam) - TRACK_PADDING)
                      / (double)(rect.right - 2 * TRACK_PADDING);
    fraction = clamp_double(fraction, 0.0, 1.0);

    int position = POS_MIN + (int)lround(fraction * (POS_MAX - POS_MIN));
    if (set_position(hwnd, position))
        SendMessageW(GetParent(hwnd), WM_HSCROLL, MAKEWPARAM(SB_THUMBTRACK, 0), (LPARAM)hwnd);
}

static void paint_slider(HWND hwnd, HDC dc, RECT rect)
{
    double fraction = (get_position(hwnd) - POS_MIN) / (double)(POS_MAX - POS_MIN);
    int left = rect.left + TRACK_PADDING;
    int right = rect.right - TRACK_PADDING;
    int cy = (rect.top + rect.bottom) / 2;
    int knob_x = left + (int)lround(clamp_double(fraction, 0.0, 1.0) * (right - left));

    fill_rect(dc, &rect, C_BG);
    draw_box(dc, make_rect(left, cy - 1, right, cy + 1), C_LINE, NOCLR);
    draw_box(dc, make_rect(left, cy - 1, knob_x, cy + 1), C_BLUE, NOCLR);
    draw_box(dc, make_rect(knob_x - 4, cy - 9, knob_x + 4, cy + 9),
             GetCapture() == hwnd ? C_BLUE : C_TEXT, NOCLR);
}

LRESULT CALLBACK slider_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
        case WM_CREATE:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, POS_DEFAULT);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case SLIDER_SET_POS:
            set_position(hwnd, clamp_position((int)lparam));
            return 0;

        case SLIDER_GET_POS:
            return get_position(hwnd);

        case WM_LBUTTONDOWN:
            SetFocus(hwnd);
            SetCapture(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
            if (GetCapture() == hwnd) drag_to(hwnd, lparam);
            return 0;

        case WM_MOUSEMOVE:
            if (GetCapture() == hwnd) drag_to(hwnd, lparam);
            return 0;

        case WM_LBUTTONUP:
            if (GetCapture() == hwnd) {
                ReleaseCapture();
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT paint;
            HDC dc = BeginPaint(hwnd, &paint);
            RECT rect;
            GetClientRect(hwnd, &rect);

            PaintBuffer buffer;
            if (paint_buffer_begin(&buffer, dc, rect)) {
                paint_slider(hwnd, buffer.dc, rect);
                paint_buffer_end(&buffer);
            }
            EndPaint(hwnd, &paint);
            return 0;
        }
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}
