#include "ui/main_window.h"
#include "core/config.h"
#include "core/mapper.h"
#include "core/mouse_look.h"
#include "core/virtual_pad.h"
#include "ui/binding_capture.h"
#include "ui/control_ids.h"
#include "ui/controls/controls.h"
#include "ui/draw.h"
#include "ui/fonts.h"
#include "ui/icons.h"
#include "ui/numeric_edit.h"
#include "ui/settings_view.h"
#include "ui/theme.h"
#include "ui/tray.h"

#define WINDOW_CLASS L"StickAngleMapperIntegratedMain"
#define UI_REFRESH_MS 16
#define LABEL_WIDTH 200
#define LABEL_HEIGHT 18

/* What is currently on screen, so only changed areas get repainted. */
typedef struct LiveView {
    LeftStickState left;
    MouseLookState right;
} LiveView;

static HINSTANCE g_instance;
static HWND g_start_stop_button;
static HWND g_left_preview;
static HWND g_right_preview;
static HBRUSH g_edit_brush;
static BOOL g_exit_requested;
static LiveView g_live = { .left = { .active_macro = NO_MACRO } };

/* ---- Controller state ---------------------------------------------------- */

static void refresh_run_state(HWND window)
{
    BOOL running = virtual_pad_is_active();

    if (g_start_stop_button) {
        SetWindowTextW(g_start_stop_button, running ? L"STOP" : L"START");
        SendMessageW(g_start_stop_button, BUTTON_SET_KIND,
                     running ? BUTTON_DANGER : BUTTON_PRIMARY, 0);
    }
    if (icons_big(running)) {
        SendMessageW(window, WM_SETICON, ICON_BIG, (LPARAM)icons_big(running));
        SendMessageW(window, WM_SETICON, ICON_SMALL, (LPARAM)icons_small(running));
    }
    tray_refresh();
}

static void toggle_controller(HWND window)
{
    if (virtual_pad_is_active()) {
        virtual_pad_stop();
    } else {
        wchar_t error[256];
        if (!virtual_pad_start(error, ARRAYSIZE(error))) {
            SetForegroundWindow(window);
            MessageBoxW(window, error, APP_TITLE, MB_OK | MB_ICONERROR);
        }
    }
    refresh_run_state(window);
}

/* ---- Control creation ---------------------------------------------------- */

static HWND create_child(HWND parent, const wchar_t *class_name, const wchar_t *text,
                         DWORD extra_style, int x, int y, int width, int height,
                         int id, INT_PTR parameter)
{
    return CreateWindowExW(0, class_name, text, WS_CHILD | WS_VISIBLE | extra_style,
                           x, y, width, height, parent, (HMENU)(INT_PTR)id,
                           g_instance, (LPVOID)parameter);
}

static HWND create_button(HWND parent, const wchar_t *text, ButtonKind kind,
                          int x, int y, int width, int height, int id)
{
    return create_child(parent, BUTTON_CLASS, text, WS_TABSTOP,
                        x, y, width, height, id, kind);
}

static void create_header(HWND window)
{
    create_button(window, L"", BUTTON_CAPTION_MIN, CLIENT_W - 92, 0, 46, 36, ID_WIN_MIN);
    create_button(window, L"", BUTTON_CAPTION_CLOSE, CLIENT_W - 46, 0, 46, 36, ID_WIN_CLOSE);
    create_button(window, L"RESET", BUTTON_GHOST, CLIENT_W - 400, 12, 68, 30, ID_RESET);
    create_button(window, L"TRAY", BUTTON_GHOST, CLIENT_W - 326, 12, 68, 30, ID_TO_TRAY);
    g_start_stop_button = create_button(window, L"START", BUTTON_PRIMARY,
                                        CLIENT_W - 250, 12, 110, 30, ID_START_STOP);
}

/* One macro: angle dial, key button and angle box. */
static void create_macro_group(HWND window, int macro)
{
    static const struct { int bind, angle, dial; } ids[MACRO_COUNT] = {
        { ID_BIND1, ID_ANGLE1, ID_DIAL1 },
        { ID_BIND2, ID_ANGLE2, ID_DIAL2 },
    };
    int top = macro_block_top(macro) + LABEL_ROW_H;
    int field_x = COL1_X + 140;

    g_widgets.macro_dial[macro] = create_child(
        window, ANGLE_DIAL_CLASS, L"", 0, COL1_X, top, 120, 120, ids[macro].dial, macro);
    g_widgets.macro_key_button[macro] = create_button(
        window, L"", BUTTON_KEY, field_x, top, 104, 32, ids[macro].bind);
    g_widgets.macro_angle_edit[macro] = numeric_edit_create(
        window, g_instance, ids[macro].angle,
        make_rect(field_x, top + 40, field_x + 104, top + 72), L"");
}

/* A slider with its number box. */
static void create_sensitivity_row(HWND window, int y, int slider_id, int edit_id,
                                   HWND *slider, HWND *edit)
{
    *slider = create_child(window, SLIDER_CLASS, L"", WS_TABSTOP,
                           COL3_X + 20, y, 124, 24, slider_id, 0);
    *edit = numeric_edit_create(window, g_instance, edit_id,
                                make_rect(COL3_X + 156, y, COL3_X + 210, y + 24), L"1.000");
}

static void create_mouse_group(HWND window)
{
    g_right_preview = create_child(window, STICK_PREVIEW_CLASS, L"", 0,
                                   COL3_X, CONTENT_TOP, 120, 120,
                                   ID_RIGHT_PREVIEW, PREVIEW_RIGHT_STICK);

    create_sensitivity_row(window, SENS_X_ROW_Y, ID_SENS_X_SLIDER, ID_SENS_X_EDIT,
                           &g_widgets.sensitivity_x_slider, &g_widgets.sensitivity_x_edit);
    create_sensitivity_row(window, SENS_Y_ROW_Y, ID_SENS_Y_SLIDER, ID_SENS_Y_EDIT,
                           &g_widgets.sensitivity_y_slider, &g_widgets.sensitivity_y_edit);

    g_widgets.invert_y_toggle = create_button(window, L"Invert Y", BUTTON_TOGGLE,
                                              COL3_X, INVERT_ROW_Y, 140, 22, ID_INVERT_Y);
    g_widgets.a_key_button = create_button(window, L"P", BUTTON_KEY,
                                           COL3_X + 20, A_ROW_Y, 190, 30, ID_A_BIND);
}

/* Creation order is also the stacking order of the child windows. */
static void create_controls(HWND window)
{
    create_header(window);
    for (int i = 0; i < MACRO_COUNT; ++i)
        create_macro_group(window, i);
    g_left_preview = create_child(window, STICK_PREVIEW_CLASS, L"", 0,
                                  COL2_X, CONTENT_TOP, 240, 240,
                                  ID_LEFT_PREVIEW, PREVIEW_LEFT_STICK);
    create_mouse_group(window);
}

/* ---- Painting ------------------------------------------------------------ */

static void draw_label(HDC dc, int x, int y, const wchar_t *text, COLORREF color)
{
    draw_text(dc, g_fonts.label, color, text,
              make_rect(x, y, x + LABEL_WIDTH, y + LABEL_HEIGHT),
              DT_LEFT | DT_VCENTER | DT_SINGLELINE, 2);
}

/* The "X", "Y" and "A" captions in front of mouse look rows. */
static void draw_row_caption(HDC dc, int y, int height, const wchar_t *text)
{
    draw_text(dc, g_fonts.label, C_MUTED, text,
              make_rect(COL3_X, y, COL3_X + 16, y + height),
              DT_LEFT | DT_VCENTER | DT_SINGLELINE, 0);
}

static void draw_column_divider(HDC dc, int column_x)
{
    RECT divider = make_rect(column_x - 15, BODY_TOP, column_x - 14, BODY_BOTTOM);
    fill_rect(dc, &divider, C_LINE);
}

static void paint_window(HDC dc, RECT client)
{
    fill_rect(dc, &client, C_BG);

    draw_text(dc, g_fonts.title, C_TEXT, L"STICK ANGLE MAPPER",
              make_rect(20, 12, 400, 44), DT_LEFT | DT_VCENTER | DT_SINGLELINE, 3);

    draw_column_divider(dc, COL2_X);
    draw_column_divider(dc, COL3_X);

    /* Labels light up: blue while a macro is active, red while Alt is held. */
    for (int i = 0; i < MACRO_COUNT; ++i) {
        wchar_t text[32];
        _snwprintf(text, 32, L"MACRO %d", i + 1);
        draw_label(dc, COL1_X, macro_block_top(i), text,
                   g_live.left.active_macro == i ? C_BLUE : C_MUTED);
    }
    draw_label(dc, COL2_X, BODY_TOP, L"LEFT STICK",
               g_live.left.active_macro != NO_MACRO ? C_BLUE : C_MUTED);
    draw_label(dc, COL3_X, BODY_TOP, L"MOUSE LOOK",
               g_live.right.alt_down ? C_RED : C_MUTED);

    draw_row_caption(dc, SENS_X_ROW_Y, 24, L"X");
    draw_row_caption(dc, SENS_Y_ROW_Y, 24, L"Y");
    draw_row_caption(dc, A_ROW_Y, 30, L"A");

    numeric_edit_paint_frames(dc);
}

static void invalidate_label(HWND window, int x, int y)
{
    RECT label = make_rect(x, y, x + LABEL_WIDTH, y + LABEL_HEIGHT);
    InvalidateRect(window, &label, FALSE);
}

/* Called on a timer: repaint whatever the live input has changed. */
static void refresh_live_view(HWND window)
{
    LiveView previous = g_live;
    g_live.left = mapper_left_stick();
    g_live.right = mouse_look_peek();

    if (g_live.left.x != previous.left.x || g_live.left.y != previous.left.y)
        InvalidateRect(g_left_preview, NULL, FALSE);
    if (g_live.right.x != previous.right.x || g_live.right.y != previous.right.y)
        InvalidateRect(g_right_preview, NULL, FALSE);

    int was_active = previous.left.active_macro;
    int active = g_live.left.active_macro;
    if (active != was_active) {
        if (was_active != NO_MACRO)
            invalidate_label(window, COL1_X, macro_block_top(was_active));
        if (active != NO_MACRO)
            invalidate_label(window, COL1_X, macro_block_top(active));
    }
    if (g_live.right.alt_down != previous.right.alt_down)
        invalidate_label(window, COL3_X, BODY_TOP);
}

/* ---- Message handlers ---------------------------------------------------- */

static void round_window_corners(HWND window)
{
    RECT rect;
    GetWindowRect(window, &rect);
    SetWindowRgn(window,
                 CreateRoundRectRgn(0, 0, rect.right - rect.left + 1,
                                    rect.bottom - rect.top + 1, 6, 6),
                 TRUE);
}

static void on_create(HWND window)
{
    mouse_look_remember_foreground();
    round_window_corners(window);

    if (icons_big(FALSE)) {
        SendMessageW(window, WM_SETICON, ICON_BIG, (LPARAM)icons_big(FALSE));
        SendMessageW(window, WM_SETICON, ICON_SMALL, (LPARAM)icons_small(FALSE));
    }
    create_controls(window);

    for (int i = 0; i < MACRO_COUNT; ++i)
        settings_view_refresh_macro(i);
    settings_view_refresh_mouse();
    refresh_run_state(window);

    SetTimer(window, TIMER_UI, UI_REFRESH_MS, NULL);
}

static void on_destroy(HWND window)
{
    tray_remove_icon();
    KillTimer(window, TIMER_UI);
    KillTimer(window, TIMER_CAPTURE);

    mapper_stop();          /* before the controller it writes to */
    virtual_pad_stop();
    virtual_pad_unload_library();

    config_save();
    PostQuitMessage(0);
}

static void on_button_clicked(HWND window, int id)
{
    switch (id) {
        case ID_START_STOP: toggle_controller(window); break;
        case ID_TO_TRAY:    tray_hide_window(window); break;
        case ID_WIN_MIN:    ShowWindow(window, SW_MINIMIZE); break;
        case ID_WIN_CLOSE:  SendMessageW(window, WM_CLOSE, 0, 0); break;
        case ID_RESET:      settings_view_reset_defaults(); break;
        case ID_BIND1:      binding_capture_begin(window, CAPTURE_MACRO1); break;
        case ID_BIND2:      binding_capture_begin(window, CAPTURE_MACRO2); break;
        case ID_A_BIND:     binding_capture_begin(window, CAPTURE_A_BUTTON); break;
        case ID_INVERT_Y:
            settings_view_set_invert_y(
                SendMessageW(g_widgets.invert_y_toggle, BM_GETCHECK, 0, 0) == BST_CHECKED);
            break;
    }
}

/* Handles buttons, menu items and edit box focus changes. */
static void on_command(HWND window, int id, int code)
{
    if (numeric_edit_is_id(id) && (code == EN_SETFOCUS || code == EN_KILLFOCUS)) {
        if (code == EN_KILLFOCUS)
            numeric_edit_commit(id);
        InvalidateRect(window, NULL, FALSE);    /* update the focus highlight */
        return;
    }

    if (id == ID_TRAY_START_STOP) {
        toggle_controller(window);
    } else if (id == ID_TRAY_EXIT) {
        g_exit_requested = TRUE;
        tray_remove_icon();
        DestroyWindow(window);
    } else if (code == BN_CLICKED) {
        on_button_clicked(window, id);
    }
}

static void on_slider_moved(HWND slider)
{
    Axis axis;
    if (slider == g_widgets.sensitivity_x_slider)      axis = AXIS_X;
    else if (slider == g_widgets.sensitivity_y_slider) axis = AXIS_Y;
    else return;

    int position = (int)SendMessageW(slider, SLIDER_GET_POS, 0, 0);
    settings_view_set_sensitivity(axis, position / SLIDER_UNITS_PER_SENSITIVITY);
}

static void on_paint(HWND window)
{
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);
    RECT client;
    GetClientRect(window, &client);

    PaintBuffer buffer;
    if (paint_buffer_begin(&buffer, dc, paint.rcPaint)) {
        paint_window(buffer.dc, client);
        paint_buffer_end(&buffer);
    }
    EndPaint(window, &paint);
}

/* Lets the user drag the frameless window by the empty header area. */
static LRESULT on_hit_test(HWND window, WPARAM wparam, LPARAM lparam)
{
    LRESULT hit = DefWindowProcW(window, WM_NCHITTEST, wparam, lparam);
    if (hit == HTCLIENT) {
        POINT cursor = { GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam) };
        ScreenToClient(window, &cursor);
        if (cursor.y < HEADER_DRAG_H)
            return HTCAPTION;
    }
    return hit;
}

static LRESULT CALLBACK main_window_proc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
        case WM_CREATE:
            on_create(window);
            return 0;

        case WM_DESTROY:
            on_destroy(window);
            return 0;

        case WM_CLOSE:
            /* Closing only hides to the tray; "Exit program" really quits. */
            if (g_exit_requested)
                DestroyWindow(window);
            else
                tray_hide_window(window);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT:
            on_paint(window);
            return 0;

        case WM_NCHITTEST:
            return on_hit_test(window, wparam, lparam);

        case WM_CTLCOLOREDIT:
            SetTextColor((HDC)wparam, C_TEXT);
            SetBkColor((HDC)wparam, C_FIELD);
            return (LRESULT)g_edit_brush;

        case WM_LBUTTONDOWN:
            SetFocus(window);   /* commits any edit box that has focus */
            return 0;

        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE && binding_capture_is_active()) {
                binding_capture_cancel();
                return 0;
            }
            break;

        case WM_COMMAND:
            on_command(window, LOWORD(wparam), HIWORD(wparam));
            return 0;

        case WM_HSCROLL:
            on_slider_moved((HWND)lparam);
            return 0;

        case WM_TIMER:
            if (wparam == TIMER_UI)
                refresh_live_view(window);
            else if (wparam == TIMER_CAPTURE)
                binding_capture_poll();
            return 0;

        case WM_TRAYICON:
            if (lparam == WM_LBUTTONUP || lparam == WM_LBUTTONDBLCLK)
                tray_restore_window(window);
            else if (lparam == WM_RBUTTONUP || lparam == WM_CONTEXTMENU)
                tray_show_menu(window);
            return 0;
    }

    return DefWindowProcW(window, msg, wparam, lparam);
}

/* ---- Public API ---------------------------------------------------------- */

HWND main_window_create(HINSTANCE instance)
{
    g_instance = instance;
    g_edit_brush = CreateSolidBrush(C_FIELD);

    WNDCLASSW window_class;
    ZeroMemory(&window_class, sizeof(window_class));
    window_class.lpfnWndProc = main_window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursor(NULL, IDC_ARROW);
    window_class.hIcon = icons_big(FALSE) ? icons_big(FALSE)
                                          : LoadIcon(NULL, IDI_APPLICATION);
    window_class.lpszClassName = WINDOW_CLASS;
    if (!RegisterClassW(&window_class))
        return NULL;

    /* Frameless window, centred on the work area. */
    const DWORD style = WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int x = work.left + (work.right - work.left - CLIENT_W) / 2;
    int y = work.top + (work.bottom - work.top - CLIENT_H) / 2;

    return CreateWindowExW(0, WINDOW_CLASS, APP_TITLE, style,
                           x, y, CLIENT_W, CLIENT_H, NULL, NULL, instance, NULL);
}

void main_window_free_resources(void)
{
    if (g_edit_brush) DeleteObject(g_edit_brush);
}
