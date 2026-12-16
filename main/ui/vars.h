#ifndef EEZ_LVGL_UI_VARS_H
#define EEZ_LVGL_UI_VARS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// enum declarations

// Flow global variables

enum FlowGlobalVariables {
    FLOW_GLOBAL_VARIABLE_BLINK_PHASE = 0
};

// Native global variables

extern int32_t get_var_rpm_v();
extern void set_var_rpm_v(int32_t value);
extern int32_t get_var_rpm_c();
extern void set_var_rpm_c(int32_t value);
extern int32_t get_var_rpm_h();
extern void set_var_rpm_h(int32_t value);
extern int32_t get_var_rpm_red();
extern void set_var_rpm_red(int32_t value);
extern int32_t get_var_mode_id();
extern void set_var_mode_id(int32_t value);
extern int32_t get_var_fuel();
extern void set_var_fuel(int32_t value);
extern int32_t get_var_lock_state();
extern void set_var_lock_state(int32_t value);
extern float get_var_mileage();
extern void set_var_mileage(float value);
extern int32_t get_var_range();
extern void set_var_range(int32_t value);
extern const char *get_var_nav_dist_text();
extern void set_var_nav_dist_text(const char *value);
extern const char *get_var_nav_street();
extern void set_var_nav_street(const char *value);
extern const char *get_var_nav_eta_text();
extern void set_var_nav_eta_text(const char *value);
extern int32_t get_var_gear_pos();
extern void set_var_gear_pos(int32_t value);
extern bool get_var_nav_active();
extern void set_var_nav_active(bool value);
extern int32_t get_var_nav_icon();
extern void set_var_nav_icon(int32_t value);
extern int32_t get_var_speed_value();
extern void set_var_speed_value(int32_t value);
extern int32_t get_var_odometer_reading();
extern void set_var_odometer_reading(int32_t value);
extern float get_var_battery_voltage();
extern void set_var_battery_voltage(float value);
extern float get_var_coolant_temp();
extern void set_var_coolant_temp(float value);
extern bool get_var_left_indicator_value();
extern void set_var_left_indicator_value(bool value);
extern bool get_var_right_indicator_value();
extern void set_var_right_indicator_value(bool value);
extern bool get_var_hazard_value();
extern void set_var_hazard_value(bool value);
extern int32_t get_var_tyre_pressure();
extern void set_var_tyre_pressure(int32_t value);
extern int32_t get_var_call_state();
extern void set_var_call_state(int32_t value);
extern const char *get_var_call_name();
extern void set_var_call_name(const char *value);
extern int32_t get_var_view();
extern void set_var_view(int32_t value);

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_VARS_H*/