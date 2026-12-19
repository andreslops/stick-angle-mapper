#include "core/mapper.h"
#include "core/config.h"
#include "core/key_state.h"
#include "core/mouse_look.h"
#include "core/raw_input.h"
#include "core/util.h"
#include "core/virtual_pad.h"

#include <mmsystem.h>

#define STOP_TIMEOUT_MS 1500

/* Input events wake the output thread at once. This is how often it also checks
   for changes that come without an event. */
#define POLL_INTERVAL_MS 1

static HANDLE g_thread;
static HANDLE g_ready;          /* set once g_has_raw_input is known */
static BOOL g_has_raw_input;
static volatile LONG g_running = 1;
static volatile LONG g_paused;

static CRITICAL_SECTION g_left_lock;
static LeftStickState g_left = { 0.0, 0.0, NO_MACRO };   /* guarded by g_left_lock */

/* Remembers press order so the most recently pressed macro wins. */
typedef struct MacroKeys {
    BOOL down[MACRO_COUNT];
    ULONGLONG pressed_at[MACRO_COUNT];
    ULONGLONG press_count;
} MacroKeys;

static void update_macro_keys(MacroKeys *keys, const Settings *settings)
{
    for (int i = 0; i < MACRO_COUNT; ++i) {
        BOOL down = key_state_is_down(settings->macros[i].vk);
        if (down && !keys->down[i])
            keys->pressed_at[i] = ++keys->press_count;
        keys->down[i] = down;
    }
}

static int latest_held_macro(const MacroKeys *keys)
{
    int latest = NO_MACRO;
    for (int i = 0; i < MACRO_COUNT; ++i) {
        if (keys->down[i] &&
            (latest == NO_MACRO || keys->pressed_at[i] > keys->pressed_at[latest]))
            latest = i;
    }
    return latest;
}

static LeftStickState left_stick_for(const Settings *settings, int macro)
{
    LeftStickState stick = { 0.0, 0.0, macro };
    if (macro != NO_MACRO) {
        double radians = settings->macros[macro].angle_deg * (M_PI / 180.0);
        stick.x = cos(radians);
        stick.y = sin(radians);
    }
    return stick;
}

/* Converts [-1, 1] to the signed 16-bit range of a thumbstick axis. */
static SHORT axis_to_short(double value)
{
    value = clamp_double(value, -1.0, 1.0);
    if (value >= 0.0)
        return (SHORT)lround(value * 32767.0);
    return (SHORT)lround(value * 32768.0);
}

static void publish_left_stick(LeftStickState stick)
{
    EnterCriticalSection(&g_left_lock);
    g_left = stick;
    LeaveCriticalSection(&g_left_lock);
}

/* One pass: read input, build the report, send it. */
static void update_controller(MacroKeys *keys)
{
    Settings settings = config_get();
    update_macro_keys(keys, &settings);

    BOOL paused = InterlockedCompareExchange(&g_paused, 0, 0) != 0;

    int macro = paused ? NO_MACRO : latest_held_macro(keys);
    LeftStickState left = left_stick_for(&settings, macro);
    publish_left_stick(left);

    MouseLookState right = mouse_look_poll();

    XUSB_REPORT report;
    ZeroMemory(&report, sizeof(report));
    if (!paused) {
        report.sThumbLX = axis_to_short(left.x);
        report.sThumbLY = axis_to_short(left.y);
        report.sThumbRX = axis_to_short(right.x);
        report.sThumbRY = axis_to_short(right.y);
        if (key_state_is_down(settings.mouse.a_vk))
            report.wButtons |= XUSB_GAMEPAD_A;
    }

    virtual_pad_submit(&report);
}

static DWORD WINAPI output_thread(LPVOID unused)
{
    (void)unused;
    MacroKeys keys = { 0 };

    /* Stay on time while the game loads every core. This thread is nearly always
       waiting, so it takes no noticeable time from the game. */
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    timeBeginPeriod(1);

    g_has_raw_input = raw_input_start();
    SetEvent(g_ready);

    while (InterlockedCompareExchange(&g_running, 1, 1)) {
        update_controller(&keys);
        raw_input_wait(POLL_INTERVAL_MS);
    }

    if (g_has_raw_input)
        raw_input_stop();
    timeEndPeriod(1);
    return 0;
}

/* Windows 11 otherwise ignores timeBeginPeriod() while the app is hidden in the
   tray. Older versions reject this call, which is harmless. */
static void keep_timer_resolution_when_hidden(void)
{
    PROCESS_POWER_THROTTLING_STATE state;
    ZeroMemory(&state, sizeof(state));
    state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    state.ControlMask = PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION;
    state.StateMask = 0;
    SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling,
                          &state, sizeof(state));
}

void mapper_init(void)
{
    InitializeCriticalSection(&g_left_lock);
}

void mapper_destroy(void)
{
    DeleteCriticalSection(&g_left_lock);
}

BOOL mapper_start(void)
{
    keep_timer_resolution_when_hidden();

    g_ready = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!g_ready) return FALSE;

    g_thread = CreateThread(NULL, 0, output_thread, NULL, 0, NULL);
    if (g_thread)
        WaitForSingleObject(g_ready, INFINITE);

    CloseHandle(g_ready);
    g_ready = NULL;
    return g_thread != NULL;
}

BOOL mapper_has_raw_input(void)
{
    return g_has_raw_input;
}

void mapper_stop(void)
{
    InterlockedExchange(&g_running, 0);
    if (!g_thread) return;

    WaitForSingleObject(g_thread, STOP_TIMEOUT_MS);
    CloseHandle(g_thread);
    g_thread = NULL;
}

void mapper_set_paused(BOOL paused)
{
    InterlockedExchange(&g_paused, paused ? 1 : 0);
}

LeftStickState mapper_left_stick(void)
{
    EnterCriticalSection(&g_left_lock);
    LeftStickState stick = g_left;
    LeaveCriticalSection(&g_left_lock);
    return stick;
}
