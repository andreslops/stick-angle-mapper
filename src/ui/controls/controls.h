/* The custom controls. Create them with CreateWindowEx using the class names
   below, after calling controls_register(). */
#ifndef UI_CONTROLS_H
#define UI_CONTROLS_H

#include "common.h"

/* Angle dial: click or drag to set a macro's angle.
   CreateWindowEx parameter: the macro index. */
#define ANGLE_DIAL_CLASS L"StickAngleDialControl"

/* Stick preview: shows a live stick position.
   CreateWindowEx parameter: one of PreviewSource. */
#define STICK_PREVIEW_CLASS L"StickPreviewControl"
typedef enum PreviewSource { PREVIEW_LEFT_STICK, PREVIEW_RIGHT_STICK } PreviewSource;

/* Button: sends WM_COMMAND / BN_CLICKED to its parent, and supports
   BM_SETCHECK / BM_GETCHECK for the toggle kind.
   CreateWindowEx parameter: one of ButtonKind. */
#define BUTTON_CLASS L"StickGameButton"
typedef enum ButtonKind {
    BUTTON_PRIMARY,
    BUTTON_DANGER,
    BUTTON_GHOST,
    BUTTON_KEY,             /* key binding field */
    BUTTON_TOGGLE,          /* checkbox */
    BUTTON_CAPTION_MIN,
    BUTTON_CAPTION_CLOSE
} ButtonKind;
#define BUTTON_SET_KIND (WM_USER + 10)  /* wParam: ButtonKind */

/* Sensitivity slider: positions are in thousandths of sensitivity. Sends
   WM_HSCROLL to its parent while the user drags. */
#define SLIDER_CLASS L"StickGameSlider"
#define SLIDER_SET_POS (WM_USER + 11)   /* lParam: position */
#define SLIDER_GET_POS (WM_USER + 12)   /* returns the position */
#define SLIDER_UNITS_PER_SENSITIVITY 1000.0

void controls_register(HINSTANCE instance);

/* Window procedures, registered by controls_register(). */
LRESULT CALLBACK angle_dial_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK stick_preview_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK button_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK slider_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

#endif
