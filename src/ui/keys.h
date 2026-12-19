/* Information about virtual-key codes for the binding UI. */
#ifndef UI_KEYS_H
#define UI_KEYS_H

#include "common.h"

/* Display name of a key or mouse button. The returned string may be
   overwritten by the next call. */
const wchar_t *key_name(int vk);

/* Alt keys cannot be bound, because Left Alt drives mouse look. */
BOOL key_is_reserved(int vk);

#endif
