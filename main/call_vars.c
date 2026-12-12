/*
 * call_vars.c - incoming call pop-up data for the EEZ cluster
 *
 * EEZ native variables:
 *   call_state  integer  (0 none, 1 incoming, 2 active, 3 ended/missed)
 *   call_name   string   (caller name or number)
 *
 * The BLE task only fills a staging buffer (ui_call_on_packet).
 * The LVGL timer copies it into the EEZ variables (ui_call_poll).
 */

#include "call_vars.h"
#include "vars.h"

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_timer.h"

#define UI_FAKE_CALL        1       /* 1 = cycle a fake call every 30 s (bench test) */
#define CALL_ENDED_SHOW_MS  3000    /* "Call ended" stays visible this long          */
#define CALL_STALE_MS       20000   /* phone app must repeat the packet every ~5 s   */

static inline uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

/* ---- EEZ native variables ---- */
static volatile int32_t call_state = 0;
static char call_name[32] = "";

int32_t get_var_call_state(void)            { return call_state; }
void    set_var_call_state(int32_t v)       { call_state = v; }
const char *get_var_call_name(void)         { return call_name; }
void    set_var_call_name(const char *v)    { (void)v; }

/* ---- staging buffer (BLE task -> LVGL task) ---- */
static struct {
    uint8_t state;
    char    name[32];
    bool    dirty;
} stage;

static SemaphoreHandle_t call_mutex;
static uint32_t state_since_ms;

void ui_call_init(void)
{
    call_mutex = xSemaphoreCreateMutex();
}

static void trim_utf8(char *s, size_t n)
{
    if (n == 0) return;
    size_t i = n;
    while (i > 0 && (((uint8_t)s[i - 1]) & 0xC0) == 0x80) i--;
    if (i == 0) { s[0] = 0; return; }
    uint8_t lead = (uint8_t)s[i - 1];
    size_t need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    if (n - (i - 1) < need) s[i - 1] = 0;
}

void ui_call_on_packet(const uint8_t *d, size_t len)
{
    if (!call_mutex || len < 1) return;

    uint8_t st = d[0] <= 3 ? d[0] : 0;
    char name[32] = {0};
    size_t n = len - 1;
    if (n > sizeof(name) - 1) n = sizeof(name) - 1;
    memcpy(name, d + 1, n);
    name[n] = 0;
    trim_utf8(name, n);

    if (xSemaphoreTake(call_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        stage.state = st;
        memcpy(stage.name, name, sizeof stage.name);
        stage.dirty = true;
        xSemaphoreGive(call_mutex);
    }
}

#if UI_FAKE_CALL
static void fake_call(uint32_t now)
{
    static int last_phase = -1;
    uint32_t t = now % 30000;
    int phase = t < 10000 ? 0 : t < 18000 ? 1 : t < 24000 ? 2 : t < 27000 ? 3 : 0;
    if (phase != last_phase) {
        last_phase = phase;
        uint8_t p[1 + 12] = { (uint8_t)phase, 'R','a','h','u','l',' ','S','h','a','r','m','a' };
        ui_call_on_packet(p, sizeof p);
    }
}
#endif

void ui_call_poll(void)
{
    uint32_t now = now_ms();

#if UI_FAKE_CALL
    fake_call(now);
#endif

    if (call_mutex && xSemaphoreTake(call_mutex, 0) == pdTRUE) {
        if (stage.dirty) {
            stage.dirty = false;
            if (call_state != stage.state) state_since_ms = now;
            call_state = stage.state;
            memcpy(call_name, stage.name, sizeof call_name);
            state_since_ms = now;     /* every packet counts as a heartbeat */
        }
        xSemaphoreGive(call_mutex);
    }

    /* "Call ended" disappears by itself */
    if (call_state == 3 && (now - state_since_ms) > CALL_ENDED_SHOW_MS) call_state = 0;

    /* If the phone app dies while ringing, don't leave the banner stuck */
    if ((call_state == 1 || call_state == 2) && (now - state_since_ms) > CALL_STALE_MS) call_state = 0;
}
