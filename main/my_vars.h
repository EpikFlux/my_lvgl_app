#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Call once, after ui_init() (EEZ) and before the LVGL loop starts. */
void ui_vars_init(void);

/* Call from the LVGL task every loop, right BEFORE ui_tick().
 * Applies timeouts, clamps, RPM smoothing, blink, page switching. */
void ui_vars_poll(void);

/* Call from the CAN task for every received frame (any task is fine,
 * it only writes plain variables, never LVGL). */
void ui_vars_on_can(uint32_t id, const uint8_t *data, uint8_t len);

/* Call from the BLE write callback with the raw navigation packet. */
void ui_vars_on_nav_packet(const uint8_t *data, size_t len);

/* true while 0x100 frames keep arriving (use it for a "no signal" icon later) */
bool ui_vars_can_ok(void);

#ifdef __cplusplus
}
#endif
