/* The one virtual Xbox 360 controller, provided by ViGEmClient.dll.
   The DLL is loaded at runtime, so no ViGEm headers or import library are
   needed to build. All functions are thread safe. */
#ifndef CORE_VIRTUAL_PAD_H
#define CORE_VIRTUAL_PAD_H

#include "common.h"

/* Matches the XUSB_REPORT layout expected by ViGEmClient. */
typedef struct XUSB_REPORT {
    USHORT wButtons;
    BYTE bLeftTrigger;
    BYTE bRightTrigger;
    SHORT sThumbLX;
    SHORT sThumbLY;
    SHORT sThumbRX;
    SHORT sThumbRY;
} XUSB_REPORT;

#define XUSB_GAMEPAD_A 0x1000u

void virtual_pad_init(void);
void virtual_pad_destroy(void);

/* Plugs the controller in. On failure, writes a user-facing message to `error`. */
BOOL virtual_pad_start(wchar_t *error, size_t error_capacity);
void virtual_pad_stop(void);
BOOL virtual_pad_is_active(void);

/* Sends a report if the controller is plugged in and the report changed. */
void virtual_pad_submit(const XUSB_REPORT *report);

/* Releases ViGEmClient.dll. Call after virtual_pad_stop(). */
void virtual_pad_unload_library(void);

#endif
