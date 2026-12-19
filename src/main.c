/* Stick Angle Mapper + Mouse Free Look.

   One virtual Xbox 360 controller shared by every feature:
     - left stick:  two bindable fixed-angle macros
     - right stick: mouse free look while Left Alt is held
     - A button:    bindable keyboard/mouse input

   core/ holds the input and controller logic, ui/ the windows and drawing. */
#include "common.h"
#include "core/config.h"
#include "core/mapper.h"
#include "core/mouse_look.h"
#include "core/virtual_pad.h"
#include "ui/antialias.h"
#include "ui/controls/controls.h"
#include "ui/fonts.h"
#include "ui/icons.h"
#include "ui/main_window.h"

#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#endif

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show)
{
    (void)previous;
    (void)command_line;

    config_init();
    virtual_pad_init();
    mapper_init();
    mouse_look_init();

    antialias_init();
    fonts_create();
    icons_create();
    controls_register(instance);

    HWND window = main_window_create(instance);
    if (!window)
        return 1;

    if (!mapper_start()) {
        MessageBoxW(window, L"Could not start the controller output thread.",
                    APP_TITLE, MB_OK | MB_ICONERROR);
        DestroyWindow(window);
        return 1;
    }

    if (!mapper_has_raw_input()) {
        MessageBoxW(window,
                    L"Raw mouse/keyboard input registration failed. The angle mapper "
                    L"will still work, but mouse free look will not.",
                    APP_TITLE, MB_OK | MB_ICONWARNING);
    }

    ShowWindow(window, show);
    UpdateWindow(window);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    antialias_shutdown();
    fonts_destroy();
    main_window_free_resources();
    icons_destroy();

    mouse_look_destroy();
    mapper_destroy();
    virtual_pad_destroy();
    config_destroy();
    return (int)msg.wParam;
}
