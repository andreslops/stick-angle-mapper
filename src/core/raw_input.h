/* Receives mouse and keyboard Raw Input, even while another window (the game)
   has focus, and forwards it to key_state and mouse_look. Input is never
   suppressed. Use all functions from one thread, which receives the events. */
#ifndef CORE_RAW_INPUT_H
#define CORE_RAW_INPUT_H

#include "common.h"

BOOL raw_input_start(void);
void raw_input_stop(void);

/* Waits until input arrives or the timeout passes, then forwards everything
   received so far. Without raw_input_start() this only waits. */
void raw_input_wait(DWORD timeout_ms);

#endif
