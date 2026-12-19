/* Flat button: primary, danger, ghost, key binding, checkbox and the window
   caption buttons. Its whole state lives in GWLP_USERDATA. */
#include "ui/binding_capture.h"
#include "ui/controls/controls.h"
#include "ui/draw.h"
#include "ui/fonts.h"
#include "ui/theme.h"

#define STATE_KIND_MASK 0xFF    /* low byte: ButtonKind */
#define STATE_HOVER     0x100
#define STATE_PRESSED   0x200
#define STATE_CHECKED   0x400

#define CENTERED (DT_CENTER | DT_VCENTER | DT_SINGLELINE)
#define BLACK RGB(0, 0, 0)
#define WHITE RGB(255, 255, 255)

typedef struct ButtonLook {
    BOOL hover;
    BOOL pressed;           /* mouse held down over the button */
    BOOL checked;
} ButtonLook;

static void store_state(HWND hwnd, LONG_PTR state)
{
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, state);
    InvalidateRect(hwnd, NULL, FALSE);
}

/* ---- Painting ------------------------------------------------------------ */

static void paint_solid(HDC dc, RECT rect, const wchar_t *text, COLORREF base, ButtonLook look)
{
    COLORREF fill = look.pressed ? mix_color(base, BLACK, 0.3)
                  : look.hover   ? mix_color(base, WHITE, 0.18)
                  : base;
    fill_rect(dc, &rect, fill);
    draw_text(dc, g_fonts.button, WHITE, text, rect, CENTERED, 2);
}

static void paint_ghost(HDC dc, RECT rect, const wchar_t *text, ButtonLook look)
{
    draw_box(dc, rect, look.pressed ? C_FIELD : C_BG, look.hover ? C_BLUE : C_LINE);
    draw_text(dc, g_fonts.button, look.hover ? C_TEXT : C_MUTED, text, rect, CENTERED, 2);
}

static void paint_key_field(HDC dc, RECT rect, const wchar_t *text, ButtonLook look,
                            BOOL capturing)
{
    draw_box(dc, rect, C_FIELD, capturing ? C_RED : look.hover ? C_BLUE : C_LINE);
    draw_text(dc, g_fonts.body, capturing ? C_RED : C_TEXT, text, rect, CENTERED, 0);
}

static void paint_checkbox(HDC dc, RECT rect, const wchar_t *text, ButtonLook look)
{
    int cy = (rect.top + rect.bottom) / 2;
    RECT check = make_rect(rect.left, cy - 7, rect.left + 14, cy + 7);
    RECT label = make_rect(rect.left + 22, rect.top, rect.right, rect.bottom);

    draw_box(dc, check, look.checked ? C_BLUE : C_FIELD,
             (look.checked || look.hover) ? C_BLUE : C_LINE);
    draw_text(dc, g_fonts.body, C_TEXT, text, label,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE, 0);
}

static void paint_caption_button(HDC dc, RECT rect, BOOL is_close, ButtonLook look)
{
    COLORREF background = C_BG;
    if (look.hover) {
        if (!is_close)         background = C_LINE;
        else if (look.pressed) background = mix_color(C_RED, BLACK, 0.3);
        else                   background = C_RED;
    }
    COLORREF glyph = look.hover ? WHITE : C_MUTED;
    int cx = (rect.left + rect.right) / 2;
    int cy = (rect.top + rect.bottom) / 2;

    fill_rect(dc, &rect, background);
    if (is_close) {
        draw_line(dc, cx - 5, cy - 5, cx + 6, cy + 6, 1, glyph);
        draw_line(dc, cx - 5, cy + 5, cx + 6, cy - 6, 1, glyph);
    } else {
        draw_line(dc, cx - 5, cy, cx + 6, cy, 1, glyph);
    }
}

static void paint_button(HWND hwnd, HDC dc, RECT rect)
{
    LONG_PTR state = GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    ButtonKind kind = (ButtonKind)(state & STATE_KIND_MASK);
    ButtonLook look;
    look.hover = (state & STATE_HOVER) != 0;
    look.pressed = look.hover && (state & STATE_PRESSED);
    look.checked = (state & STATE_CHECKED) != 0;

    wchar_t text[96];
    GetWindowTextW(hwnd, text, 96);

    fill_rect(dc, &rect, C_BG);

    switch (kind) {
        case BUTTON_PRIMARY:
            paint_solid(dc, rect, text, C_BLUE, look);
            break;
        case BUTTON_DANGER:
            paint_solid(dc, rect, text, C_RED, look);
            break;
        case BUTTON_GHOST:
            paint_ghost(dc, rect, text, look);
            break;
        case BUTTON_KEY:
            paint_key_field(dc, rect, text, look, binding_capture_button() == hwnd);
            break;
        case BUTTON_TOGGLE:
            paint_checkbox(dc, rect, text, look);
            break;
        case BUTTON_CAPTION_MIN:
            paint_caption_button(dc, rect, FALSE, look);
            break;
        case BUTTON_CAPTION_CLOSE:
            paint_caption_button(dc, rect, TRUE, look);
            break;
    }
}

/* ---- Behaviour ----------------------------------------------------------- */

static void start_hover(HWND hwnd, LONG_PTR state)
{
    TRACKMOUSEEVENT tracking;
    ZeroMemory(&tracking, sizeof(tracking));
    tracking.cbSize = sizeof(tracking);
    tracking.dwFlags = TME_LEAVE;
    tracking.hwndTrack = hwnd;
    TrackMouseEvent(&tracking);

    store_state(hwnd, state | STATE_HOVER);
}

/* A click counts only if the mouse is released over the button. */
static void finish_click(HWND hwnd, LONG_PTR state, LPARAM lparam)
{
    POINT cursor = { GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam) };
    RECT rect;
    GetClientRect(hwnd, &rect);
    BOOL inside = PtInRect(&rect, cursor);

    if (GetCapture() == hwnd) ReleaseCapture();

    state &= ~(LONG_PTR)STATE_PRESSED;
    if (inside && (state & STATE_KIND_MASK) == BUTTON_TOGGLE)
        state ^= STATE_CHECKED;
    store_state(hwnd, state);

    if (inside)
        SendMessageW(GetParent(hwnd), WM_COMMAND,
                     MAKEWPARAM(GetDlgCtrlID(hwnd), BN_CLICKED), (LPARAM)hwnd);
}

LRESULT CALLBACK button_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    LONG_PTR state = GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
        case WM_CREATE: {
            const CREATESTRUCTW *create = (const CREATESTRUCTW *)lparam;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)create->lpCreateParams);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_SETTEXT: {
            LRESULT result = DefWindowProcW(hwnd, msg, wparam, lparam);
            InvalidateRect(hwnd, NULL, FALSE);
            return result;
        }

        case WM_MOUSEMOVE:
            if (!(state & STATE_HOVER))
                start_hover(hwnd, state);
            return 0;

        case WM_MOUSELEAVE:
            store_state(hwnd, state & ~(LONG_PTR)STATE_HOVER);
            return 0;

        case WM_LBUTTONDOWN:
            SetFocus(hwnd);
            SetCapture(hwnd);
            store_state(hwnd, state | STATE_PRESSED | STATE_HOVER);
            return 0;

        case WM_LBUTTONUP:
            if (state & STATE_PRESSED)
                finish_click(hwnd, state, lparam);
            return 0;

        case BUTTON_SET_KIND:
            store_state(hwnd, (state & ~(LONG_PTR)STATE_KIND_MASK) | (wparam & STATE_KIND_MASK));
            return 0;

        case BM_SETCHECK: {
            LONG_PTR updated = (wparam == BST_CHECKED) ? (state | STATE_CHECKED)
                                                       : (state & ~(LONG_PTR)STATE_CHECKED);
            if (updated != state) store_state(hwnd, updated);
            return 0;
        }

        case BM_GETCHECK:
            return (state & STATE_CHECKED) ? BST_CHECKED : BST_UNCHECKED;

        case WM_PAINT: {
            PAINTSTRUCT paint;
            HDC dc = BeginPaint(hwnd, &paint);
            RECT rect;
            GetClientRect(hwnd, &rect);

            PaintBuffer buffer;
            if (paint_buffer_begin(&buffer, dc, rect)) {
                paint_button(hwnd, buffer.dc, rect);
                paint_buffer_end(&buffer);
            }
            EndPaint(hwnd, &paint);
            return 0;
        }
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}
