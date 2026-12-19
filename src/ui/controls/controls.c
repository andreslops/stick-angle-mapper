#include "ui/controls/controls.h"

static void register_class(HINSTANCE instance, const wchar_t *name, WNDPROC proc,
                           HCURSOR cursor)
{
    WNDCLASSW window_class;
    ZeroMemory(&window_class, sizeof(window_class));
    window_class.lpfnWndProc = proc;
    window_class.hInstance = instance;
    window_class.hCursor = cursor;
    window_class.lpszClassName = name;
    RegisterClassW(&window_class);
}

void controls_register(HINSTANCE instance)
{
    register_class(instance, ANGLE_DIAL_CLASS, angle_dial_proc, LoadCursor(NULL, IDC_CROSS));
    register_class(instance, STICK_PREVIEW_CLASS, stick_preview_proc, LoadCursor(NULL, IDC_ARROW));
    register_class(instance, BUTTON_CLASS, button_proc, LoadCursor(NULL, IDC_HAND));
    register_class(instance, SLIDER_CLASS, slider_proc, LoadCursor(NULL, IDC_HAND));
}
