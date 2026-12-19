#include "ui/settings_view.h"
#include "core/mouse_look.h"
#include "ui/controls/controls.h"
#include "ui/keys.h"

#define SAVE_DELAY_MS 500

SettingsWidgets g_widgets;
static UINT_PTR g_save_timer;

static void CALLBACK on_save_timer(HWND window, UINT msg, UINT_PTR id, DWORD time)
{
    (void)window; (void)msg; (void)time;
    KillTimer(NULL, id);
    g_save_timer = 0;
    config_save();
}

/* Saves once changes pause, because writing the file on every step of a drag
   makes the drag stutter. */
static void save_soon(void)
{
    g_save_timer = SetTimer(NULL, g_save_timer, SAVE_DELAY_MS, on_save_timer);
    if (!g_save_timer)
        config_save();
}

/* All helpers skip widgets that have not been created yet. */
static void set_text(HWND widget, const wchar_t *text)
{
    if (widget) SetWindowTextW(widget, text);
}

static void set_number(HWND widget, const wchar_t *format, double value)
{
    wchar_t text[64];
    _snwprintf(text, 64, format, value);
    set_text(widget, text);
}

static void set_slider(HWND slider, double sensitivity)
{
    if (slider)
        SendMessageW(slider, SLIDER_SET_POS, 0,
                     (LPARAM)lround(sensitivity * SLIDER_UNITS_PER_SENSITIVITY));
}

void settings_view_refresh_macro(int macro)
{
    Macro settings = config_get().macros[macro];

    set_text(g_widgets.macro_key_button[macro], key_name(settings.vk));
    set_number(g_widgets.macro_angle_edit[macro], L"%.1f", settings.angle_deg);
    if (g_widgets.macro_dial[macro])
        InvalidateRect(g_widgets.macro_dial[macro], NULL, TRUE);
}

void settings_view_refresh_mouse(void)
{
    MouseLookSettings settings = config_get().mouse;

    set_slider(g_widgets.sensitivity_x_slider, settings.sensitivity_x);
    set_slider(g_widgets.sensitivity_y_slider, settings.sensitivity_y);
    set_number(g_widgets.sensitivity_x_edit, L"%.3f", settings.sensitivity_x);
    set_number(g_widgets.sensitivity_y_edit, L"%.3f", settings.sensitivity_y);

    if (g_widgets.invert_y_toggle)
        SendMessageW(g_widgets.invert_y_toggle, BM_SETCHECK,
                     settings.invert_y ? BST_CHECKED : BST_UNCHECKED, 0);
    set_text(g_widgets.a_key_button, key_name(settings.a_vk));
}

void settings_view_set_macro_angle(int macro, double angle_deg)
{
    config_set_macro_angle(macro, angle_deg);
    settings_view_refresh_macro(macro);
    save_soon();
}

void settings_view_set_macro_vk(int macro, int vk)
{
    config_set_macro_vk(macro, vk);
    settings_view_refresh_macro(macro);
    save_soon();
}

void settings_view_set_a_vk(int vk)
{
    config_set_a_vk(vk);
    settings_view_refresh_mouse();
    save_soon();
}

void settings_view_set_sensitivity(Axis axis, double value)
{
    config_set_sensitivity(axis, value);
    settings_view_refresh_mouse();
    save_soon();
}

void settings_view_set_invert_y(BOOL invert_y)
{
    config_set_invert_y(invert_y);
    settings_view_refresh_mouse();
    save_soon();
}

void settings_view_reset_defaults(void)
{
    config_reset_defaults();
    mouse_look_reset();

    for (int i = 0; i < MACRO_COUNT; ++i)
        settings_view_refresh_macro(i);
    settings_view_refresh_mouse();
    save_soon();
}
