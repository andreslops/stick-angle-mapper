/* Mouse free look: while Left Alt is held, relative mouse movement steers the
   right stick. Releasing Alt centres it. All functions are thread safe. */
#ifndef CORE_MOUSE_LOOK_H
#define CORE_MOUSE_LOOK_H

#include "common.h"

typedef struct MouseLookState {
    double x, y;            /* right stick, inside the unit circle, y up */
    BOOL alt_down;
} MouseLookState;

void mouse_look_init(void);
void mouse_look_destroy(void);

/* Records the current foreground window; a later change releases Alt. */
void mouse_look_remember_foreground(void);

/* Events from Raw Input. */
void mouse_look_on_alt(BOOL down);
void mouse_look_on_mouse_move(LONG dx, LONG dy);

/* Re-checks the Alt key, then returns the up-to-date state. */
MouseLookState mouse_look_poll(void);

/* Returns the state as it is, without re-checking Alt. */
MouseLookState mouse_look_peek(void);

/* Centres the stick and treats Alt as released until it is pressed again. */
void mouse_look_release(void);

/* Centres the stick and forgets all Raw Input history about Alt. */
void mouse_look_reset(void);

#endif
