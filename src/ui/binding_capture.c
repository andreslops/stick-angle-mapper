#include "ui/binding_capture.h"
#include "core/mapper.h"
#include "core/mouse_look.h"
#include "ui/control_ids.h"
#include "ui/keys.h"
#include "ui/settings_view.h"

#define POLL_INTERVAL_MS 10

static CaptureTarget g_target = CAPTURE_NONE;
static HWND g_owner;
static BYTE g_was_down[256];    /* so keys already held are ignored */

static HWND button_for(CaptureTarget target)
{
    switch (target) {
        case CAPTURE_MACRO1:
        case CAPTURE_MACRO2:   return g_widgets.macro_key_button[target];
        case CAPTURE_A_BUTTON: return g_widgets.a_key_button;
        default:               return NULL;
    }
}

/* Restores the button text to the current binding. */
static void refresh_target(CaptureTarget target)
{
    if (target == CAPTURE_MACRO1 || target == CAPTURE_MACRO2)
        settings_view_refresh_macro(target);
    else if (target == CAPTURE_A_BUTTON)
        settings_view_refresh_mouse();
}

static void assign_key(CaptureTarget target, int vk)
{
    if (target == CAPTURE_MACRO1 || target == CAPTURE_MACRO2)
        settings_view_set_macro_vk(target, vk);
    else if (target == CAPTURE_A_BUTTON)
        settings_view_set_a_vk(vk);
}

static BOOL is_down(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

static void end_capture(BOOL restore_text)
{
    CaptureTarget target = g_target;
    g_target = CAPTURE_NONE;
    mapper_set_paused(FALSE);
    KillTimer(g_owner, TIMER_CAPTURE);

    if (restore_text && target != CAPTURE_NONE)
        refresh_target(target);

    HWND button = button_for(target);
    if (button)
        InvalidateRect(button, NULL, FALSE);    /* drop the red capture look */
}

void binding_capture_begin(HWND owner, CaptureTarget target)
{
    CaptureTarget previous = g_target;
    g_owner = owner;
    g_target = target;
    mapper_set_paused(TRUE);

    if (previous != CAPTURE_NONE)
        refresh_target(previous);

    for (int vk = 0; vk < 256; ++vk)
        g_was_down[vk] = (BYTE)is_down(vk);

    HWND button = button_for(target);
    if (button)
        SetWindowTextW(button, L"Press a key...");

    mouse_look_release();
    SetTimer(owner, TIMER_CAPTURE, POLL_INTERVAL_MS, NULL);
}

/* Looks for the first newly pressed key. */
void binding_capture_poll(void)
{
    CaptureTarget target = g_target;
    if (target == CAPTURE_NONE)
        return;

    for (int vk = 1; vk < 255; ++vk) {
        BOOL down = is_down(vk);
        BOOL newly_pressed = down && !g_was_down[vk];
        g_was_down[vk] = (BYTE)down;

        if (!newly_pressed || key_is_reserved(vk) ||
            vk == VK_PACKET || vk == VK_PROCESSKEY)
            continue;

        if (vk == VK_ESCAPE) {
            end_capture(TRUE);
        } else {
            assign_key(target, vk == VK_BACK ? 0 : vk);
            end_capture(FALSE);
        }
        return;
    }
}

void binding_capture_cancel(void)
{
    end_capture(TRUE);
}

BOOL binding_capture_is_active(void)
{
    return g_target != CAPTURE_NONE;
}

HWND binding_capture_button(void)
{
    return button_for(g_target);
}
