#include "ui/tray.h"
#include "core/config.h"
#include "core/virtual_pad.h"
#include "ui/control_ids.h"
#include "ui/icons.h"

#include <shellapi.h>

#define TRAY_ICON_ID 1

static NOTIFYICONDATAW g_icon;
static BOOL g_icon_added;

static void set_tooltip(const wchar_t *text)
{
    wcsncpy(g_icon.szTip, text, ARRAYSIZE(g_icon.szTip) - 1);
    g_icon.szTip[ARRAYSIZE(g_icon.szTip) - 1] = L'\0';
}

void tray_refresh(void)
{
    if (!g_icon_added) return;

    BOOL running = virtual_pad_is_active();
    g_icon.uFlags = NIF_TIP | NIF_ICON;
    if (icons_small(running))
        g_icon.hIcon = icons_small(running);
    set_tooltip(running ? L"Stick Angle Mapper — controller running"
                        : L"Stick Angle Mapper — controller stopped");
    Shell_NotifyIconW(NIM_MODIFY, &g_icon);
}

static BOOL add_icon(HWND window)
{
    if (g_icon_added) return TRUE;

    HICON icon = icons_small(virtual_pad_is_active());

    ZeroMemory(&g_icon, sizeof(g_icon));
    g_icon.cbSize = sizeof(g_icon);
    g_icon.hWnd = window;
    g_icon.uID = TRAY_ICON_ID;
    g_icon.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_icon.uCallbackMessage = WM_TRAYICON;
    g_icon.hIcon = icon ? icon : LoadIcon(NULL, IDI_APPLICATION);
    set_tooltip(L"Stick Angle Mapper");

    if (!Shell_NotifyIconW(NIM_ADD, &g_icon))
        return FALSE;

    g_icon_added = TRUE;
    tray_refresh();
    return TRUE;
}

void tray_remove_icon(void)
{
    if (!g_icon_added) return;
    Shell_NotifyIconW(NIM_DELETE, &g_icon);
    g_icon_added = FALSE;
    ZeroMemory(&g_icon, sizeof(g_icon));
}

void tray_hide_window(HWND window)
{
    config_save();
    if (!add_icon(window)) {
        MessageBoxW(window, L"Could not create the system tray icon.",
                    APP_TITLE, MB_OK | MB_ICONERROR);
        return;
    }
    ShowWindow(window, SW_HIDE);
}

void tray_restore_window(HWND window)
{
    ShowWindow(window, SW_SHOW);
    ShowWindow(window, SW_RESTORE);
    SetForegroundWindow(window);
    tray_remove_icon();
}

void tray_show_menu(HWND window)
{
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    AppendMenuW(menu, MF_STRING, ID_TRAY_START_STOP,
                virtual_pad_is_active() ? L"Stop controller" : L"Start controller");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, L"Exit program");

    POINT cursor;
    GetCursorPos(&cursor);
    SetForegroundWindow(window);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
                   cursor.x, cursor.y, 0, window, NULL);
    DestroyMenu(menu);

    /* Required by the shell so the menu dismisses correctly. */
    PostMessageW(window, WM_NULL, 0, 0);
}
