/* The frameless main window: layout, painting and message handling. */
#ifndef UI_MAIN_WINDOW_H
#define UI_MAIN_WINDOW_H

#include "common.h"

/* Registers the window class and creates the window (not yet shown).
   Returns NULL on failure. */
HWND main_window_create(HINSTANCE instance);

/* Frees GDI objects owned by the window. Call after the message loop. */
void main_window_free_resources(void);

#endif
