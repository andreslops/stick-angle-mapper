/* Which keys and mouse buttons are held. Raw Input events are applied at once;
   polling covers keys without usable events and recovers from missed ones.
   Not thread safe: use from the output thread only. */
#ifndef CORE_KEY_STATE_H
#define CORE_KEY_STATE_H

#include "common.h"

/* Windows may update the polled key state slightly after sending the Raw Input
   event, so the two may disagree for this long before polling is believed. */
#define KEY_SETTLE_MS 50

/* Events from Raw Input. Shift, Ctrl and Alt need their left/right key code. */
void key_state_on_event(int vk, BOOL down);

BOOL key_state_is_down(int vk);

#endif
