/* User settings: the single source of truth, persisted to an INI file beside
   the EXE. All functions are thread safe. Setters change memory only; call
   config_save() to write the file. */
#ifndef CORE_CONFIG_H
#define CORE_CONFIG_H

#include "common.h"

#define MACRO_COUNT 2

#define SENSITIVITY_MIN     0.01
#define SENSITIVITY_MAX     4.0
#define SENSITIVITY_DEFAULT 1.0

typedef enum Axis { AXIS_X, AXIS_Y } Axis;

/* A key that holds the left stick at a fixed angle. */
typedef struct Macro {
    int vk;                 /* virtual-key code, 0 = unbound */
    double angle_deg;       /* 0 = right, 90 = up */
} Macro;

typedef struct MouseLookSettings {
    double sensitivity_x;
    double sensitivity_y;
    BOOL invert_y;
    int a_vk;               /* key bound to the A button, 0 = unbound */
} MouseLookSettings;

typedef struct Settings {
    Macro macros[MACRO_COUNT];
    MouseLookSettings mouse;
} Settings;

void config_init(void);     /* also loads the INI file */
void config_destroy(void);
void config_save(void);
void config_reset_defaults(void);

/* Returns a consistent copy of all settings. */
Settings config_get(void);

void config_set_macro_vk(int macro, int vk);
void config_set_macro_angle(int macro, double angle_deg);   /* wraps to [0, 360) */
void config_set_a_vk(int vk);
void config_set_sensitivity(Axis axis, double value);       /* clamps to range */
void config_set_invert_y(BOOL invert_y);

#endif
