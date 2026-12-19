#include "core/raw_input.h"
#include "core/key_state.h"
#include "core/mouse_look.h"

#define WINDOW_CLASS L"StickAngleMapperRawInput"

#define HID_PAGE_GENERIC_DESKTOP 0x01
#define HID_USAGE_MOUSE          0x02
#define HID_USAGE_KEYBOARD       0x06

#define RIGHT_SHIFT_SCAN_CODE 0x36

static HWND g_window;

static BOOL set_devices(DWORD flags, HWND target)
{
    const USHORT usages[] = { HID_USAGE_MOUSE, HID_USAGE_KEYBOARD };
    RAWINPUTDEVICE devices[ARRAYSIZE(usages)];
    ZeroMemory(devices, sizeof(devices));

    for (size_t i = 0; i < ARRAYSIZE(usages); ++i) {
        devices[i].usUsagePage = HID_PAGE_GENERIC_DESKTOP;
        devices[i].usUsage = usages[i];
        devices[i].dwFlags = flags;
        devices[i].hwndTarget = target;
    }

    return RegisterRawInputDevices(devices, ARRAYSIZE(devices), sizeof(RAWINPUTDEVICE));
}

/* ---- Decoding ------------------------------------------------------------ */

static void on_mouse(const RAWMOUSE *mouse)
{
    static const struct { USHORT down, up; int vk; } buttons[] = {
        { RI_MOUSE_LEFT_BUTTON_DOWN,   RI_MOUSE_LEFT_BUTTON_UP,   VK_LBUTTON },
        { RI_MOUSE_RIGHT_BUTTON_DOWN,  RI_MOUSE_RIGHT_BUTTON_UP,  VK_RBUTTON },
        { RI_MOUSE_MIDDLE_BUTTON_DOWN, RI_MOUSE_MIDDLE_BUTTON_UP, VK_MBUTTON },
        { RI_MOUSE_BUTTON_4_DOWN,      RI_MOUSE_BUTTON_4_UP,      VK_XBUTTON1 },
        { RI_MOUSE_BUTTON_5_DOWN,      RI_MOUSE_BUTTON_5_UP,      VK_XBUTTON2 },
    };
    for (size_t i = 0; i < ARRAYSIZE(buttons); ++i) {
        if (mouse->usButtonFlags & buttons[i].down)
            key_state_on_event(buttons[i].vk, TRUE);
        if (mouse->usButtonFlags & buttons[i].up)
            key_state_on_event(buttons[i].vk, FALSE);
    }

    if (!(mouse->usFlags & MOUSE_MOVE_ABSOLUTE))
        mouse_look_on_mouse_move(mouse->lLastX, mouse->lLastY);
}

/* Returns the code GetAsyncKeyState uses for the key, or 0 to leave the key to
   polling. */
static int key_code(const RAWKEYBOARD *keyboard)
{
    BOOL extended = (keyboard->Flags & RI_KEY_E0) != 0;

    switch (keyboard->VKey) {
        case VK_SHIFT:
            if (extended) return 0;     /* fake Shift sent around some keys */
            return keyboard->MakeCode == RIGHT_SHIFT_SCAN_CODE ? VK_RSHIFT : VK_LSHIFT;
        case VK_CONTROL:
            return extended ? VK_RCONTROL : VK_LCONTROL;
        case VK_MENU:
            return extended ? VK_RMENU : VK_LMENU;

        /* Without the prefix these are numpad keys, whose code depends on
           Num Lock. */
        case VK_INSERT: case VK_DELETE: case VK_HOME: case VK_END:
        case VK_PRIOR: case VK_NEXT: case VK_CLEAR:
        case VK_LEFT: case VK_RIGHT: case VK_UP: case VK_DOWN:
            return extended ? keyboard->VKey : 0;

        case 0xFF:                      /* part of a longer sequence, not a key */
            return 0;
        default:
            return keyboard->VKey;
    }
}

static void on_keyboard(const RAWKEYBOARD *keyboard)
{
    int vk = key_code(keyboard);
    BOOL down = !(keyboard->Flags & RI_KEY_BREAK);

    key_state_on_event(vk, down);
    if (vk == VK_LMENU)
        mouse_look_on_alt(down);
}

static void process(HRAWINPUT handle)
{
    RAWINPUT raw;   /* large enough for mouse and keyboard events */
    UINT size = sizeof(raw);
    if (GetRawInputData(handle, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) == (UINT)-1)
        return;

    if (raw.header.dwType == RIM_TYPEMOUSE)
        on_mouse(&raw.data.mouse);
    else if (raw.header.dwType == RIM_TYPEKEYBOARD)
        on_keyboard(&raw.data.keyboard);
}

static LRESULT CALLBACK window_proc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_INPUT)
        process((HRAWINPUT)lparam);
    return DefWindowProcW(window, msg, wparam, lparam);     /* also frees WM_INPUT data */
}

/* ---- Public API ---------------------------------------------------------- */

BOOL raw_input_start(void)
{
    HINSTANCE instance = GetModuleHandleW(NULL);

    WNDCLASSW window_class;
    ZeroMemory(&window_class, sizeof(window_class));
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.lpszClassName = WINDOW_CLASS;
    if (!RegisterClassW(&window_class))
        return FALSE;

    g_window = CreateWindowExW(0, WINDOW_CLASS, L"", 0, 0, 0, 0, 0,
                               HWND_MESSAGE, NULL, instance, NULL);
    if (g_window && set_devices(RIDEV_INPUTSINK, g_window))
        return TRUE;

    raw_input_stop();
    return FALSE;
}

void raw_input_stop(void)
{
    if (g_window) {
        set_devices(RIDEV_REMOVE, NULL);
        DestroyWindow(g_window);
        g_window = NULL;
    }
    UnregisterClassW(WINDOW_CLASS, GetModuleHandleW(NULL));
}

void raw_input_wait(DWORD timeout_ms)
{
    MsgWaitForMultipleObjectsEx(0, NULL, timeout_ms, QS_ALLINPUT, MWMO_INPUTAVAILABLE);

    MSG msg;
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        DispatchMessageW(&msg);
}
