#include "core/config.h"
#include "core/util.h"

#define INI_FILE_NAME L"stick_angle_mapper.ini"
#define MOUSE_SECTION L"MouseFreeLook"

static const Settings DEFAULT_SETTINGS = {
    .macros = {
        { .vk = VK_XBUTTON1, .angle_deg = 245.0 },
        { .vk = VK_XBUTTON2, .angle_deg = 295.0 },
    },
    .mouse = {
        .sensitivity_x = SENSITIVITY_DEFAULT,
        .sensitivity_y = SENSITIVITY_DEFAULT,
        .invert_y = FALSE,
        .a_vk = 'P',
    },
};

static Settings g_settings;     /* guarded by g_lock */
static CRITICAL_SECTION g_lock;
static wchar_t g_ini_path[MAX_PATH];

/* ---- INI access ---------------------------------------------------------- */

static void macro_section_name(wchar_t *out, size_t capacity, int macro)
{
    /* The section is called "Action" for compatibility with existing files. */
    _snwprintf(out, capacity, L"Action%d", macro + 1);
}

static int read_int(const wchar_t *section, const wchar_t *key, int fallback)
{
    return GetPrivateProfileIntW(section, key, fallback, g_ini_path);
}

static double read_double(const wchar_t *section, const wchar_t *key, double fallback)
{
    wchar_t fallback_text[64], text[64];
    _snwprintf(fallback_text, 64, L"%.6f", fallback);
    GetPrivateProfileStringW(section, key, fallback_text, text, 64, g_ini_path);

    double value;
    return parse_decimal(text, &value) ? value : fallback;
}

static void write_int(const wchar_t *section, const wchar_t *key, int value)
{
    wchar_t text[64];
    _snwprintf(text, 64, L"%d", value);
    WritePrivateProfileStringW(section, key, text, g_ini_path);
}

static void write_double(const wchar_t *section, const wchar_t *key, double value)
{
    wchar_t text[64];
    _snwprintf(text, 64, L"%.3f", value);
    WritePrivateProfileStringW(section, key, text, g_ini_path);
}

static double read_sensitivity(const wchar_t *key, double fallback)
{
    return clamp_double(read_double(MOUSE_SECTION, key, fallback),
                        SENSITIVITY_MIN, SENSITIVITY_MAX);
}

static void load(void)
{
    for (int i = 0; i < MACRO_COUNT; ++i) {
        const Macro *fallback = &DEFAULT_SETTINGS.macros[i];
        wchar_t section[16];
        macro_section_name(section, 16, i);

        g_settings.macros[i].vk = read_int(section, L"vk", fallback->vk);
        g_settings.macros[i].angle_deg =
            normalize_angle(read_double(section, L"angle", fallback->angle_deg));
    }

    const MouseLookSettings *fallback = &DEFAULT_SETTINGS.mouse;
    MouseLookSettings *mouse = &g_settings.mouse;

    mouse->sensitivity_x = read_sensitivity(L"sensitivity_x", fallback->sensitivity_x);
    mouse->sensitivity_y = read_sensitivity(L"sensitivity_y", fallback->sensitivity_y);
    mouse->invert_y = read_int(MOUSE_SECTION, L"invert_y", fallback->invert_y) ? TRUE : FALSE;
    mouse->a_vk = read_int(MOUSE_SECTION, L"a_vk", fallback->a_vk);
}

/* ---- Public API ---------------------------------------------------------- */

void config_init(void)
{
    InitializeCriticalSection(&g_lock);
    path_beside_exe(g_ini_path, MAX_PATH, INI_FILE_NAME);
    load();
}

void config_destroy(void)
{
    DeleteCriticalSection(&g_lock);
}

void config_save(void)
{
    Settings settings = config_get();

    for (int i = 0; i < MACRO_COUNT; ++i) {
        wchar_t section[16];
        macro_section_name(section, 16, i);
        write_int(section, L"vk", settings.macros[i].vk);
        write_double(section, L"angle", settings.macros[i].angle_deg);
    }

    write_double(MOUSE_SECTION, L"sensitivity_x", settings.mouse.sensitivity_x);
    write_double(MOUSE_SECTION, L"sensitivity_y", settings.mouse.sensitivity_y);
    write_int(MOUSE_SECTION, L"invert_y", settings.mouse.invert_y ? 1 : 0);
    write_int(MOUSE_SECTION, L"a_vk", settings.mouse.a_vk);
}

void config_reset_defaults(void)
{
    EnterCriticalSection(&g_lock);
    g_settings = DEFAULT_SETTINGS;
    LeaveCriticalSection(&g_lock);
}

Settings config_get(void)
{
    EnterCriticalSection(&g_lock);
    Settings copy = g_settings;
    LeaveCriticalSection(&g_lock);
    return copy;
}

void config_set_macro_vk(int macro, int vk)
{
    EnterCriticalSection(&g_lock);
    g_settings.macros[macro].vk = vk;
    LeaveCriticalSection(&g_lock);
}

void config_set_macro_angle(int macro, double angle_deg)
{
    angle_deg = normalize_angle(angle_deg);

    EnterCriticalSection(&g_lock);
    g_settings.macros[macro].angle_deg = angle_deg;
    LeaveCriticalSection(&g_lock);
}

void config_set_a_vk(int vk)
{
    EnterCriticalSection(&g_lock);
    g_settings.mouse.a_vk = vk;
    LeaveCriticalSection(&g_lock);
}

void config_set_sensitivity(Axis axis, double value)
{
    value = clamp_double(value, SENSITIVITY_MIN, SENSITIVITY_MAX);

    EnterCriticalSection(&g_lock);
    if (axis == AXIS_X)
        g_settings.mouse.sensitivity_x = value;
    else
        g_settings.mouse.sensitivity_y = value;
    LeaveCriticalSection(&g_lock);
}

void config_set_invert_y(BOOL invert_y)
{
    EnterCriticalSection(&g_lock);
    g_settings.mouse.invert_y = invert_y;
    LeaveCriticalSection(&g_lock);
}
