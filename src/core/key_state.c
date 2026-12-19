#include "core/key_state.h"

#define KEY_COUNT 256

typedef struct KeyState {
    BOOL down;
    ULONGLONG event_time;   /* of the last Raw Input event, 0 = none yet */
} KeyState;

static KeyState g_keys[KEY_COUNT];

static void set_key(int vk, BOOL down)
{
    g_keys[vk].down = down;
    g_keys[vk].event_time = GetTickCount64();
}

/* Keeps a side-independent code such as VK_SHIFT in step with its two keys. */
static void update_combined_key(int vk, int combined, int left, int right)
{
    if (vk == left || vk == right)
        set_key(combined, g_keys[left].down || g_keys[right].down);
}

void key_state_on_event(int vk, BOOL down)
{
    if (vk <= 0 || vk >= KEY_COUNT) return;

    set_key(vk, down);
    update_combined_key(vk, VK_SHIFT, VK_LSHIFT, VK_RSHIFT);
    update_combined_key(vk, VK_CONTROL, VK_LCONTROL, VK_RCONTROL);
    update_combined_key(vk, VK_MENU, VK_LMENU, VK_RMENU);
}

BOOL key_state_is_down(int vk)
{
    if (vk <= 0 || vk >= KEY_COUNT) return FALSE;

    KeyState *key = &g_keys[vk];
    BOOL polled_down = (GetAsyncKeyState(vk) & 0x8000) != 0;
    if (polled_down != key->down &&
        GetTickCount64() - key->event_time > KEY_SETTLE_MS)
        key->down = polled_down;
    return key->down;
}
