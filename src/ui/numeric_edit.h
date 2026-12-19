/* The framed number boxes for angles and sensitivities. Up/Down steps the
   value, Enter commits, and leaving the box commits too. */
#ifndef UI_NUMERIC_EDIT_H
#define UI_NUMERIC_EDIT_H

#include "common.h"

/* Creates a borderless edit box centred in `frame`. */
HWND numeric_edit_create(HWND parent, HINSTANCE instance, int id, RECT frame,
                         const wchar_t *text);

BOOL numeric_edit_is_id(int id);

/* Applies the typed text; invalid input restores the current value.
   Call when the box with this id loses focus. */
void numeric_edit_commit(int id);

/* Paints the borders into the parent, highlighting the focused box. */
void numeric_edit_paint_frames(HDC dc);

#endif
