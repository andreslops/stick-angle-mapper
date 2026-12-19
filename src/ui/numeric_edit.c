#include "ui/numeric_edit.h"
#include "core/config.h"
#include "core/util.h"
#include "ui/control_ids.h"
#include "ui/draw.h"
#include "ui/fonts.h"
#include "ui/settings_view.h"
#include "ui/theme.h"

#define EDIT_HEIGHT       20
#define EDIT_SIDE_PADDING 6
#define MAX_FRAMES        4

#define ANGLE_STEP       1.0    /* degrees */
#define SENSITIVITY_STEP 0.05

typedef struct Frame {
    HWND edit;
    RECT rect;
} Frame;

static Frame g_frames[MAX_FRAMES];
static int g_frame_count;
static WNDPROC g_default_edit_proc;

/* ---- Field lookup -------------------------------------------------------- */

/* Returns the macro whose angle box has this id, or -1. */
static int macro_for_id(int id)
{
    if (id == ID_ANGLE1) return 0;
    if (id == ID_ANGLE2) return 1;
    return -1;
}

static BOOL axis_for_id(int id, Axis *axis)
{
    if (id == ID_SENS_X_EDIT) { *axis = AXIS_X; return TRUE; }
    if (id == ID_SENS_Y_EDIT) { *axis = AXIS_Y; return TRUE; }
    return FALSE;
}

BOOL numeric_edit_is_id(int id)
{
    Axis axis;
    return macro_for_id(id) >= 0 || axis_for_id(id, &axis);
}

/* ---- Editing ------------------------------------------------------------- */

static void step_value(int id, double direction)
{
    Settings settings = config_get();
    int macro = macro_for_id(id);
    Axis axis;

    if (macro >= 0) {
        settings_view_set_macro_angle(
            macro, settings.macros[macro].angle_deg + direction * ANGLE_STEP);
    } else if (axis_for_id(id, &axis)) {
        double current = axis == AXIS_X ? settings.mouse.sensitivity_x
                                        : settings.mouse.sensitivity_y;
        settings_view_set_sensitivity(axis, current + direction * SENSITIVITY_STEP);
    }
}

static void commit_angle(int macro)
{
    wchar_t text[64];
    double angle;
    GetWindowTextW(g_widgets.macro_angle_edit[macro], text, 64);

    if (parse_decimal(text, &angle))
        settings_view_set_macro_angle(macro, angle);
    else
        settings_view_refresh_macro(macro);
}

static void commit_sensitivity(Axis axis)
{
    HWND edit = axis == AXIS_X ? g_widgets.sensitivity_x_edit : g_widgets.sensitivity_y_edit;
    wchar_t text[64];
    double value;
    GetWindowTextW(edit, text, 64);

    if (parse_decimal(text, &value) && value >= SENSITIVITY_MIN && value <= SENSITIVITY_MAX) {
        settings_view_set_sensitivity(axis, value);
    } else {
        MessageBeep(MB_ICONWARNING);
        settings_view_refresh_mouse();
    }
}

void numeric_edit_commit(int id)
{
    int macro = macro_for_id(id);
    Axis axis;

    if (macro >= 0)
        commit_angle(macro);
    else if (axis_for_id(id, &axis))
        commit_sensitivity(axis);
}

static LRESULT CALLBACK edit_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_KEYDOWN) {
        if (wparam == VK_RETURN) {
            SetFocus(GetParent(hwnd));  /* losing focus commits */
            return 0;
        }
        if (wparam == VK_UP || wparam == VK_DOWN) {
            step_value(GetDlgCtrlID(hwnd), wparam == VK_UP ? 1.0 : -1.0);
            return 0;
        }
    }
    return CallWindowProcW(g_default_edit_proc, hwnd, msg, wparam, lparam);
}

/* ---- Creation and painting ----------------------------------------------- */

HWND numeric_edit_create(HWND parent, HINSTANCE instance, int id, RECT frame,
                         const wchar_t *text)
{
    int width = frame.right - frame.left;
    int height = frame.bottom - frame.top;
    HWND edit = CreateWindowExW(
        0, L"EDIT", text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | ES_CENTER,
        frame.left + EDIT_SIDE_PADDING, frame.top + (height - EDIT_HEIGHT) / 2,
        width - 2 * EDIT_SIDE_PADDING, EDIT_HEIGHT,
        parent, (HMENU)(INT_PTR)id, instance, NULL);
    SendMessageW(edit, WM_SETFONT, (WPARAM)g_fonts.body, TRUE);

    WNDPROC previous = (WNDPROC)SetWindowLongPtrW(edit, GWLP_WNDPROC, (LONG_PTR)edit_proc);
    if (!g_default_edit_proc)
        g_default_edit_proc = previous;

    if (g_frame_count < MAX_FRAMES) {
        g_frames[g_frame_count].edit = edit;
        g_frames[g_frame_count].rect = frame;
        ++g_frame_count;
    }
    return edit;
}

void numeric_edit_paint_frames(HDC dc)
{
    for (int i = 0; i < g_frame_count; ++i)
        draw_box(dc, g_frames[i].rect, C_FIELD,
                 GetFocus() == g_frames[i].edit ? C_BLUE : C_LINE);
}
