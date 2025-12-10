#ifndef DBC_KEYMAPPING_H
#define DBC_KEYMAPPING_H

#include "dbc/core/core.h"

typedef struct {
    uint32_t (*scancodeToKey)(void* self, uint32_t code);
    void (*deinit)(void* self);
} DBCKeyMap;

/** Takes ownership of the pointer. Do not use, modify, or move after calling.
 * Allows setting a custom keymap to override the default implementation, which
 * only works for simple US QWERTY layouts
 */
void dbc_keymapSet(DBCKeyMap* map);

/** Convert a scancode, a device-dependent code, to a keycode, which
 * still represents a physical key, but independent of device and layout.
 *
 * @param code The scan code
 * @returns The key code
 */
uint32_t dbc_scancodeToKeycode(uint32_t code);

#endif //DBC_KEYMAPPING_H
