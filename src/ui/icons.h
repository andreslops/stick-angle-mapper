/* Window and tray icons, drawn at runtime: a ring with a needle, blue while
   the controller is running and grey while stopped. */
#ifndef UI_ICONS_H
#define UI_ICONS_H

#include "common.h"

void icons_create(void);
void icons_destroy(void);

/* These return NULL if the icon could not be created. */
HICON icons_small(BOOL running);
HICON icons_big(BOOL running);

#endif
