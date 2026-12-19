/* The output thread: receives input events, combines the bound keys and mouse
   look, and writes the result to the virtual controller at once. */
#ifndef CORE_MAPPER_H
#define CORE_MAPPER_H

#include "common.h"

#define NO_MACRO (-1)

typedef struct LeftStickState {
    double x, y;            /* y up */
    int active_macro;       /* NO_MACRO when no macro key is held */
} LeftStickState;

void mapper_init(void);
void mapper_destroy(void);

BOOL mapper_start(void);
void mapper_stop(void);

/* Valid after mapper_start(). Without Raw Input, keys are only polled and mouse
   look does not work. */
BOOL mapper_has_raw_input(void);

/* While paused, the controller stays neutral (used during key binding). */
void mapper_set_paused(BOOL paused);

LeftStickState mapper_left_stick(void);

#endif
