/* "Press a key..." mode for the key binding buttons. Esc cancels, Backspace
   clears. The controller output is paused while capturing. */
#ifndef UI_BINDING_CAPTURE_H
#define UI_BINDING_CAPTURE_H

#include "common.h"

typedef enum CaptureTarget {
    CAPTURE_NONE = -1,
    CAPTURE_MACRO1 = 0,     /* macro targets equal the macro index */
    CAPTURE_MACRO2 = 1,
    CAPTURE_A_BUTTON = 2
} CaptureTarget;

/* `owner` receives WM_TIMER / TIMER_CAPTURE and must pass it to
   binding_capture_poll(). */
void binding_capture_begin(HWND owner, CaptureTarget target);
void binding_capture_poll(void);
void binding_capture_cancel(void);

BOOL binding_capture_is_active(void);

/* The button waiting for a key, or NULL. */
HWND binding_capture_button(void);

#endif
