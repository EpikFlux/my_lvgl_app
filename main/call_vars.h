#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Call once after ui_vars_init(). */
void ui_call_init(void);

/* Call from the LVGL timer, right after ui_vars_poll() and before ui_tick(). */
void ui_call_poll(void);

/* Call from the BLE write callback of the "call" characteristic.
 * Packet: byte 0 = state (0 none, 1 incoming, 2 active, 3 ended/missed)
 *         bytes 1..N = caller name or number, UTF-8, up to 31 bytes. */
void ui_call_on_packet(const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif
