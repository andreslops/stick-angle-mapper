/* Binds the settings to their widgets. Use these functions to change a setting
   from the UI: each updates the config, refreshes the widgets and saves shortly
   afterwards. Closing the app saves at once. */
#ifndef UI_SETTINGS_VIEW_H
#define UI_SETTINGS_VIEW_H

#include "common.h"
#include "core/config.h"

/* Filled in by the main window as it creates its controls. */
typedef struct SettingsWidgets {
    HWND macro_key_button[MACRO_COUNT];
    HWND macro_angle_edit[MACRO_COUNT];
    HWND macro_dial[MACRO_COUNT];

    HWND sensitivity_x_slider;
    HWND sensitivity_x_edit;
    HWND sensitivity_y_slider;
    HWND sensitivity_y_edit;
    HWND invert_y_toggle;
    HWND a_key_button;
} SettingsWidgets;

extern SettingsWidgets g_widgets;

/* Copy the current settings into the widgets. */
void settings_view_refresh_macro(int macro);
void settings_view_refresh_mouse(void);

void settings_view_set_macro_angle(int macro, double angle_deg);
void settings_view_set_macro_vk(int macro, int vk);
void settings_view_set_a_vk(int vk);
void settings_view_set_sensitivity(Axis axis, double value);
void settings_view_set_invert_y(BOOL invert_y);
void settings_view_reset_defaults(void);

#endif
