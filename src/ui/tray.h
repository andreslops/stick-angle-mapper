/* System tray icon and menu. The window hides to the tray while the
   controller keeps running. */
#ifndef UI_TRAY_H
#define UI_TRAY_H

#include "common.h"

/* Sent to the window when the user interacts with the icon; lParam is the
   mouse message. */
#define WM_TRAYICON (WM_APP + 1)

void tray_hide_window(HWND window);
void tray_restore_window(HWND window);
void tray_remove_icon(void);

/* Updates icon and tooltip to match the controller state. */
void tray_refresh(void);

/* The chosen item arrives as WM_COMMAND (ID_TRAY_*). */
void tray_show_menu(HWND window);

#endif
