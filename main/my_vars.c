/*
 * my_vars.c - native variables for the EEZ Studio bike cluster
 * ESP32-S3, LVGL, data from STM32 over CAN (TWAI) and navigation over BLE.
 *
 * Threading rule:
 *   CAN task / BLE callback  -> only write the "raw" struct / nav staging buffer
 *   LVGL task                -> ui_vars_poll() copies raw -> EEZ variables, then ui_tick()
 * No LVGL calls happen outside the LVGL task.
 *
 * This file must be compiled as C (or the EEZ headers must be extern "C").
 * After every EEZ build, compare the signatures with src/ui/vars.h.
 */

#include "my_vars.h"
#include "vars.h"

#include <string.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_timer.h"

/* ------------------------------------------------------------------ */
/* Build options                                                       */
/* ------------------------------------------------------------------ */
#define UI_FAKE_DATA        0     /* 1 = generate fake data (bench test, no CAN/BLE needed) */
#define BLINK_IN_C          0     /* 1 = C toggles blink_phase. 0 = your Flow loop does it  */
#define VIEW_SWITCH_IN_C    0     /* 1 = C switches Main <-> nav page from the CAN "view" byte */

#define CAN_TIMEOUT_MS      500
#define NAV_TIMEOUT_MS      5000
#define BLINK_PERIOD_MS     350
#define RPM_TAU_MS          60.0f /* RPM smoothing time constant, bigger = smoother */

#if VIEW_SWITCH_IN_C
#include "screens.h"              /* loadScreen(), SCREEN_ID_MAIN, SCREEN_ID_NAV */
#endif

#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

static inline uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

/* ------------------------------------------------------------------ */
/* Variable definition helpers (getter + setter for each EEZ variable) */
/* ------------------------------------------------------------------ */
#define INT_VAR(name, init)   static volatile int32_t name = (init); \
    int32_t get_var_##name(void) { return name; } \
    void set_var_##name(int32_t v) { name = v; }

#define BOOL_VAR(name, init)  static volatile bool name = (init); \
    bool get_var_##name(void) { return name; } \
    void set_var_##name(bool v) { name = v; }

#define FLOAT_VAR(name, init) static volatile float name = (init); \
    float get_var_##name(void) { return name; } \
    void set_var_##name(float v) { name = v; }

/* strings are only written by ui_vars_poll(); the setter is a no-op */
#define STR_VAR(name, size)   static char name[size] = ""; \
    const char *get_var_##name(void) { return name; } \
    void set_var_##name(const char *v) { (void)v; }

/* ------------------------------------------------------------------ */
/* EEZ native variables (names must match the Variables panel)         */
/* ------------------------------------------------------------------ */
INT_VAR(rpm_v, 0)
INT_VAR(rpm_c, 0)
INT_VAR(rpm_h, 0)
INT_VAR(rpm_red, 0)
INT_VAR(mode_id, 0)             /* 0 ECO, 1 RAIN, 2 SPORT */
INT_VAR(fuel, 0)                /* 0..100 % */
// INT_VAR(blink_phase, 0)         /* if you untick Native in EEZ, delete this line */
INT_VAR(lock_state, 0)          /* 0 locked, 1 unlocked, 2 denied. Boot locked. */
FLOAT_VAR(mileage, 0.0f)        /* km/l */
INT_VAR(range, 0)               /* km */
INT_VAR(gear_pos, 1)            /* position scheme: 0=1st, 1=N, 2..6 = gears 2..6 */
BOOL_VAR(nav_active, false)
INT_VAR(nav_icon, 0)
INT_VAR(speed_value, 0)         /* km/h */
INT_VAR(odometer_reading, 0)    /* km */
FLOAT_VAR(battery_voltage, 0.0f)
FLOAT_VAR(coolant_temp, 0.0f)
BOOL_VAR(left_indicator_value, false)
BOOL_VAR(right_indicator_value, false)
BOOL_VAR(hazard_value, false)
INT_VAR(tyre_pressure, 0)    

STR_VAR(nav_dist_text, 16)
STR_VAR(nav_street, 48)
STR_VAR(nav_eta_text, 32)

/* ------------------------------------------------------------------ */
/* Raw data written by the CAN task                                    */
/* ------------------------------------------------------------------ */
static struct {
    volatile uint16_t rpm;
    volatile uint16_t speed_x10;       /* 0.1 km/h */
    volatile uint8_t  gear_pos;
    volatile uint8_t  flags;           /* bit0 left, bit1 right, bit2 hazard */
    volatile uint8_t  coolant_raw;     /* degC + 40 */
    volatile uint8_t  fuel;
    volatile uint16_t batt_mv;
    volatile uint8_t  mode;
    volatile uint8_t  view;            /* 0 Main, 1 nav */
    volatile uint16_t range_km;
    volatile uint8_t  lock;
    volatile uint32_t odo_km;
    volatile uint16_t mileage_x10;     /* 0.1 km/l */
    volatile uint16_t tyre_x10;        /* psi * 10, 0xFFFF = no sensor */
    volatile uint32_t last_slow_ms;    /* last 0x103 frame */
    volatile uint32_t last_rx_ms;      /* last 0x100 frame */
    volatile bool     can_seen;
} raw = { .gear_pos = 1, .coolant_raw = 40, .tyre_x10 = 0xFFFF };

/* ------------------------------------------------------------------ */
/* Navigation staging buffer (written by BLE task, copied by LVGL task)*/
/* ------------------------------------------------------------------ */
static struct {
    bool     active;
    uint8_t  icon;
    char     dist[16];
    char     eta[32];
    char     street[48];
    bool     dirty;
    uint32_t last_rx_ms;
} navs;

static SemaphoreHandle_t nav_mutex;
static bool can_ok = false;

bool ui_vars_can_ok(void) { return can_ok; }

void ui_vars_init(void)
{
    nav_mutex = xSemaphoreCreateMutex();
}

/* ------------------------------------------------------------------ */
/* CAN decoding                                                        */
/*  0x100 (20-50 ms): 0-1 rpm | 2-3 speed x10 | 4 gear_pos | 5 flags   */
/*  0x101 (200 ms):   0 coolant+40 | 1 fuel | 2-3 batt mV | 4 mode     */
/*                    5 view | 6-7 range km                            */
/*  0x102 (100 ms):   0 lock_state | 1 bit0 ignition                   */
/*  0x103 (1 s): 0-3 odometer km | 4-5 mileage x10 | 6-7 tyre psi x10 (0xFFFF = none) */
/* All multi-byte values are little endian.                            */
/* ------------------------------------------------------------------ */
void ui_vars_on_can(uint32_t id, const uint8_t *d, uint8_t len)
{
    switch (id) {
    case 0x100:
        if (len < 6) return;
        raw.rpm       = (uint16_t)(d[0] | (d[1] << 8));
        raw.speed_x10 = (uint16_t)(d[2] | (d[3] << 8));
        raw.gear_pos  = d[4];
        raw.flags     = d[5];
        raw.last_rx_ms = now_ms();
        raw.can_seen   = true;
        break;
    case 0x101:
        if (len < 8) return;
        raw.coolant_raw = d[0];
        raw.fuel        = d[1];
        raw.batt_mv     = (uint16_t)(d[2] | (d[3] << 8));
        raw.mode        = d[4];
        raw.view        = d[5];
        raw.range_km    = (uint16_t)(d[6] | (d[7] << 8));
        break;
    case 0x102:
        if (len < 1) return;
        raw.lock = d[0];
        break;
    case 0x103:
        if (len < 6) return;
        raw.odo_km      = (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
        raw.mileage_x10 = (uint16_t)(d[4] | (d[5] << 8));
        if (len >= 8) raw.tyre_x10 = (uint16_t)(d[6] | (d[7] << 8));
        raw.last_slow_ms = now_ms();
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Navigation packet (BLE write)                                       */
/*  0 active | 1 icon 0-9 | 2-3 dist m | 4-5 eta min                  */
/*  6-7 remaining in 100 m units | 8.. street name (UTF-8)             */
/* ------------------------------------------------------------------ */
static void trim_utf8(char *s, size_t n)
{
    if (n == 0) return;
    size_t i = n;
    while (i > 0 && (((uint8_t)s[i - 1]) & 0xC0) == 0x80) i--;   /* back to lead byte */
    if (i == 0) { s[0] = 0; return; }
    uint8_t lead = (uint8_t)s[i - 1];
    size_t need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    if (n - (i - 1) < need) s[i - 1] = 0;                        /* cut incomplete char */
}

void ui_vars_on_nav_packet(const uint8_t *d, size_t len)
{
    if (!nav_mutex || len < 8) return;

    unsigned m   = d[2] | (d[3] << 8);
    unsigned eta = d[4] | (d[5] << 8);
    unsigned rem = d[6] | (d[7] << 8);

    char dist[16], etat[32], street[48];

    if (m >= 1000)     snprintf(dist, sizeof dist, "%u.%u km", m / 1000, (m % 1000) / 100);
    else if (m >= 100) snprintf(dist, sizeof dist, "%u m", (m / 10) * 10);
    else               snprintf(dist, sizeof dist, "%u m", m);

    if (eta >= 60) snprintf(etat, sizeof etat, "%u h %02u min - %u.%u km", eta / 60, eta % 60, rem / 10, rem % 10);
    else           snprintf(etat, sizeof etat, "%u min - %u.%u km", eta, rem / 10, rem % 10);

    size_t n = len - 8;
    if (n > sizeof(street) - 1) n = sizeof(street) - 1;
    memcpy(street, d + 8, n);
    street[n] = 0;
    trim_utf8(street, n);

    if (xSemaphoreTake(nav_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        navs.active = d[0] != 0;
        navs.icon   = d[1] <= 9 ? d[1] : 0;
        memcpy(navs.dist, dist, sizeof navs.dist);
        memcpy(navs.eta, etat, sizeof navs.eta);
        memcpy(navs.street, street, sizeof navs.street);
        navs.dirty = true;
        navs.last_rx_ms = now_ms();
        xSemaphoreGive(nav_mutex);
    }
}

/* ------------------------------------------------------------------ */
/* Fake data for bench testing (UI_FAKE_DATA = 1)                      */
/* ------------------------------------------------------------------ */
#if UI_FAKE_DATA
static void fake_tick(uint32_t t)
{
    uint32_t ph  = t % 10000;
    uint32_t tri = ph < 5000 ? ph : 10000 - ph;          /* 0..5000..0 over 10 s */
    raw.rpm       = (uint16_t)(tri * 2);                 /* 0..10000 */
    raw.speed_x10 = (uint16_t)(raw.rpm / 6);             /* ~0..166 km/h */
    raw.gear_pos  = (uint8_t)((t / 3000) % 7);
    uint32_t sel  = (t / 4000) % 4;
    raw.flags     = sel == 1 ? 1 : sel == 2 ? 2 : sel == 3 ? 4 : 0;
    raw.coolant_raw = (uint8_t)(40 + 60 + (t / 1000) % 40);
    raw.fuel      = (uint8_t)(100 - (t / 300) % 101);
    raw.batt_mv   = 12500;
    raw.mode      = (uint8_t)((t / 4000) % 3);
    raw.view      = (t / 15000) % 2;
    raw.range_km  = 130;
    raw.lock      = ((t % 60000) < 4000) ? 0 : 1;   /* locked for 4 s, then unlocked, every 60 s */
    raw.odo_km    = 1088;
    raw.mileage_x10 = 199;
    raw.tyre_x10     = (uint16_t)(280 + tri / 62);   /* sweeps about 28..36 psi */
    raw.last_slow_ms = t;
    raw.last_rx_ms = t;
    raw.can_seen   = true;

    static uint32_t last_icon = 0xFFFFFFFF;
    uint32_t icon = (t / 2000) % 10;
    if (icon != last_icon) {
        last_icon = icon;
        uint8_t p[8 + 7] = { 1, (uint8_t)icon, 250 & 0xFF, 250 >> 8, 20, 0, 64, 0, 'M','G',' ','R','o','a','d' };
        ui_vars_on_nav_packet(p, sizeof p);
    }
}
#endif

/* ------------------------------------------------------------------ */
/* RPM split across the 4 widgets                                      */
/* ------------------------------------------------------------------ */
static void apply_rpm(int32_t rpm)
{
    rpm = CLAMP(rpm, 0, 10000);
    rpm_v   = CLAMP(rpm,        0, 2000);
    rpm_c   = CLAMP(rpm - 2000, 0, 1000);
    rpm_h   = CLAMP(rpm - 3000, 0, 6000);
    rpm_red = CLAMP(rpm - 9000, 0, 1000);
}

/* ------------------------------------------------------------------ */
/* Page switching Main <-> nav (lock page is handled by your Flow)     */
/* ------------------------------------------------------------------ */
#if VIEW_SWITCH_IN_C
static void update_view(void)
{
    static bool was_unlocked = false;
    static int  shown = 0;

    if (lock_state != 1) { was_unlocked = false; return; }

    if (!was_unlocked) {          /* your Flow loads Main on unlock */
        was_unlocked = true;
        shown = 0;
    }
    int want = raw.view ? 1 : 0;
    if (want != shown) {
        shown = want;
        lv_screen_load(want ? objects.nav : objects.main);
    }
}
#endif

/* ------------------------------------------------------------------ */
/* Main poll: call from the LVGL task before ui_tick()                 */
/* ------------------------------------------------------------------ */
void ui_vars_poll(void)
{
    uint32_t now = now_ms();

    static uint32_t last = 0;
    float dt = last ? (float)(now - last) : 20.0f;
    if (dt > 200.0f) dt = 200.0f;
    last = now;

#if UI_FAKE_DATA
    fake_tick(now);
#endif

    /* ---- 0x100 data, with signal-loss timeout ---- */
    can_ok = raw.can_seen && (now - raw.last_rx_ms) <= CAN_TIMEOUT_MS;

    static float rpm_smooth = 0.0f;
    float target = can_ok ? (float)raw.rpm : 0.0f;
    rpm_smooth += (target - rpm_smooth) * (dt / (dt + RPM_TAU_MS));
    apply_rpm((int32_t)(rpm_smooth + 0.5f));

    speed_value = can_ok ? (int32_t)((raw.speed_x10 + 5) / 10) : 0;
    left_indicator_value  = can_ok && (raw.flags & 0x01);
    right_indicator_value = can_ok && (raw.flags & 0x02);
    hazard_value          = can_ok && (raw.flags & 0x04);

    if (raw.gear_pos <= 6) gear_pos = raw.gear_pos;      /* ignore corrupt values */

    /* ---- 0x101 ---- */
    coolant_temp    = (float)((int)raw.coolant_raw - 40);
    fuel            = CLAMP((int32_t)raw.fuel, 0, 100);
    battery_voltage = raw.batt_mv / 1000.0f;
    if (raw.mode <= 2) mode_id = raw.mode;
    range           = raw.range_km;

    /* ---- 0x102: only explicit values change the lock state ---- */
    if (raw.lock <= 2) lock_state = raw.lock;

    /* ---- 0x103 ---- */
    odometer_reading = (raw.odo_km > 0x7FFFFFFFu) ? 0x7FFFFFFF : (int32_t)raw.odo_km;
    mileage          = raw.mileage_x10 / 10.0f;
    bool tyre_fresh = raw.last_slow_ms != 0 && (now - raw.last_slow_ms) <= 3000;
    if (can_ok && tyre_fresh && raw.tyre_x10 != 0xFFFF) {
        tyre_pressure = (raw.tyre_x10 + 5) / 10;      /* rounds to the nearest whole psi */
    }

    /* ---- blink (only if C owns it) ---- */
#if BLINK_IN_C
    static uint32_t t_blink = 0;
    if (now - t_blink >= BLINK_PERIOD_MS) { t_blink = now; blink_phase = !blink_phase; }
#endif

    /* ---- navigation: copy staging -> EEZ strings, with timeout ---- */
    if (nav_mutex && xSemaphoreTake(nav_mutex, 0) == pdTRUE) {
        if (navs.dirty) {
            navs.dirty = false;
            nav_active = navs.active;
            nav_icon   = navs.icon;
            memcpy(nav_dist_text, navs.dist,   sizeof nav_dist_text);
            memcpy(nav_eta_text,  navs.eta,    sizeof nav_eta_text);
            memcpy(nav_street,    navs.street, sizeof nav_street);
        }
        if (nav_active && (now - navs.last_rx_ms) > NAV_TIMEOUT_MS) nav_active = false;
        xSemaphoreGive(nav_mutex);
    }

#if VIEW_SWITCH_IN_C
    update_view();
#endif
}
