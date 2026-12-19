#include "core/mouse_look.h"
#include "core/config.h"
#include "core/key_state.h"

/* Mouse counts needed to move from centre to edge at sensitivity 1.0. */
#define COUNTS_PER_FULL_DEFLECTION 200.0

static CRITICAL_SECTION g_lock;

/* Guarded by g_lock. */
static double g_x, g_y;
static BOOL g_alt_down;          /* the value the rest of the app sees */
static BOOL g_raw_alt_seen;      /* has Raw Input told us about Alt yet? */
static BOOL g_raw_alt_down;
static ULONGLONG g_raw_alt_time; /* of the last Raw Input event about Alt */
static HWND g_last_foreground;

static void center_stick_locked(void)
{
    g_x = 0.0;
    g_y = 0.0;
}

/* Combines the Raw Input events with a direct key poll. g_lock must be held. */
static void sync_alt_locked(void)
{
    BOOL polled_down = (GetAsyncKeyState(VK_LMENU) & 0x8000) != 0;
    HWND foreground = GetForegroundWindow();

    /* After switching windows, require a fresh Alt press. */
    if (foreground != g_last_foreground) {
        g_last_foreground = foreground;
        g_raw_alt_down = FALSE;
        g_raw_alt_seen = TRUE;
    }

    BOOL down;
    if (g_raw_alt_seen) {
        if (g_raw_alt_down && !polled_down &&
            GetTickCount64() - g_raw_alt_time > KEY_SETTLE_MS)
            g_raw_alt_down = FALSE;   /* recover from a missed key-up event */
        down = g_raw_alt_down;
    } else {
        down = polled_down;
    }

    if (!down)
        center_stick_locked();
    g_alt_down = down;
}

static MouseLookState state_locked(void)
{
    MouseLookState state = { g_x, g_y, g_alt_down };
    return state;
}

void mouse_look_init(void)
{
    InitializeCriticalSection(&g_lock);
}

void mouse_look_destroy(void)
{
    DeleteCriticalSection(&g_lock);
}

void mouse_look_remember_foreground(void)
{
    g_last_foreground = GetForegroundWindow();
}

void mouse_look_on_alt(BOOL down)
{
    EnterCriticalSection(&g_lock);
    g_raw_alt_seen = TRUE;
    g_raw_alt_down = down;
    g_raw_alt_time = GetTickCount64();
    g_alt_down = down;
    if (!down)
        center_stick_locked();
    LeaveCriticalSection(&g_lock);
}

void mouse_look_on_mouse_move(LONG dx, LONG dy)
{
    MouseLookSettings settings = config_get().mouse;

    EnterCriticalSection(&g_lock);
    sync_alt_locked();

    if (g_alt_down) {
        /* Mouse Y grows downwards while stick Y grows upwards. */
        double y_direction = settings.invert_y ? 1.0 : -1.0;
        double x = g_x + ((double)dx * settings.sensitivity_x / COUNTS_PER_FULL_DEFLECTION);
        double y = g_y + ((double)dy * settings.sensitivity_y / COUNTS_PER_FULL_DEFLECTION
                          * y_direction);

        double length = hypot(x, y);
        if (length > 1.0) {
            x /= length;
            y /= length;
        }
        g_x = x;
        g_y = y;
    }

    LeaveCriticalSection(&g_lock);
}

MouseLookState mouse_look_poll(void)
{
    EnterCriticalSection(&g_lock);
    sync_alt_locked();
    MouseLookState state = state_locked();
    LeaveCriticalSection(&g_lock);
    return state;
}

MouseLookState mouse_look_peek(void)
{
    EnterCriticalSection(&g_lock);
    MouseLookState state = state_locked();
    LeaveCriticalSection(&g_lock);
    return state;
}

void mouse_look_release(void)
{
    EnterCriticalSection(&g_lock);
    center_stick_locked();
    g_raw_alt_seen = TRUE;
    g_raw_alt_down = FALSE;
    g_alt_down = FALSE;
    LeaveCriticalSection(&g_lock);
}

void mouse_look_reset(void)
{
    EnterCriticalSection(&g_lock);
    center_stick_locked();
    g_raw_alt_seen = FALSE;
    g_raw_alt_down = FALSE;
    g_alt_down = FALSE;
    LeaveCriticalSection(&g_lock);
}
