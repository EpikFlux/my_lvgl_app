#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Screens

enum ScreensEnum {
    _SCREEN_ID_FIRST = 1,
    SCREEN_ID_LOCK = 1,
    SCREEN_ID_MAIN = 2,
    SCREEN_ID_NAV = 3,
    _SCREEN_ID_LAST = 3
};

typedef struct _objects_t {
    lv_obj_t *lock;
    lv_obj_t *main;
    lv_obj_t *nav;
    lv_obj_t *obj0;
    lv_obj_t *obj1;
    lv_obj_t *obj2;
    lv_obj_t *rpm_container;
    lv_obj_t *rpm_corner;
    lv_obj_t *rpm_vertical;
    lv_obj_t *rpm_horizontal;
    lv_obj_t *rpm_red;
    lv_obj_t *rpm_numbers;
    lv_obj_t *obj3;
    lv_obj_t *obj4;
    lv_obj_t *obj5;
    lv_obj_t *obj6;
    lv_obj_t *obj7;
    lv_obj_t *obj8;
    lv_obj_t *obj9;
    lv_obj_t *obj10;
    lv_obj_t *obj11;
    lv_obj_t *obj12;
    lv_obj_t *obj13;
    lv_obj_t *obj14;
    lv_obj_t *center_console;
    lv_obj_t *speedometer;
    lv_obj_t *obj15;
    lv_obj_t *gear_n;
    lv_obj_t *gear_num;
    lv_obj_t *fuel_and_mode;
    lv_obj_t *range_value;
    lv_obj_t *obj16;
    lv_obj_t *sport_hidden;
    lv_obj_t *rain_hidden;
    lv_obj_t *road_hidden;
    lv_obj_t *fuel_indicator_low;
    lv_obj_t *fuel_indicator;
    lv_obj_t *bottom_data;
    lv_obj_t *mileage_reading_2;
    lv_obj_t *voltage_2;
    lv_obj_t *odo_reading_2;
    lv_obj_t *coolant_temp_2;
    lv_obj_t *obj17;
    lv_obj_t *obj18;
    lv_obj_t *obj19;
    lv_obj_t *tyre_pressure;
    lv_obj_t *obj20;
    lv_obj_t *obj21;
    lv_obj_t *bottom_split_11;
    lv_obj_t *bottom_split_10;
    lv_obj_t *bottom_split_12;
    lv_obj_t *bottom_split_9;
    lv_obj_t *bottom_split_8;
    lv_obj_t *obj22;
    lv_obj_t *obj23;
    lv_obj_t *obj24;
    lv_obj_t *obj25;
    lv_obj_t *obj26;
    lv_obj_t *call_popup;
    lv_obj_t *obj27;
    lv_obj_t *obj28;
    lv_obj_t *call_status;
    lv_obj_t *call_name_lbl;
    lv_obj_t *obj29;
    lv_obj_t *obj30;
    lv_obj_t *rpm_container_1;
    lv_obj_t *rpm_corner_1;
    lv_obj_t *rpm_vertical_1;
    lv_obj_t *rpm_horizontal_1;
    lv_obj_t *rpm_red_1;
    lv_obj_t *rpm_numbers_1;
    lv_obj_t *obj31;
    lv_obj_t *obj32;
    lv_obj_t *obj33;
    lv_obj_t *obj34;
    lv_obj_t *obj35;
    lv_obj_t *obj36;
    lv_obj_t *obj37;
    lv_obj_t *obj38;
    lv_obj_t *obj39;
    lv_obj_t *obj40;
    lv_obj_t *obj41;
    lv_obj_t *obj42;
    lv_obj_t *center_console_1;
    lv_obj_t *speedometer_1;
    lv_obj_t *obj43;
    lv_obj_t *gear_indicator_1_n;
    lv_obj_t *gear_indicator_1_num;
    lv_obj_t *fuel_and_mode_1;
    lv_obj_t *range_value_1;
    lv_obj_t *obj44;
    lv_obj_t *sport_hidden_1;
    lv_obj_t *rain_hidden_1;
    lv_obj_t *road_hidden_1;
    lv_obj_t *fuel_indicator_low_1;
    lv_obj_t *fuel_indicator_1;
    lv_obj_t *nav_group;
    lv_obj_t *nav_dist_text;
    lv_obj_t *nav_street;
    lv_obj_t *nav_eta_text;
    lv_obj_t *obj45;
    lv_obj_t *obj46;
    lv_obj_t *obj47;
    lv_obj_t *obj48;
    lv_obj_t *obj49;
    lv_obj_t *obj50;
    lv_obj_t *obj51;
    lv_obj_t *obj52;
    lv_obj_t *obj53;
    lv_obj_t *obj54;
    lv_obj_t *obj55;
    lv_obj_t *bottom_data_1;
    lv_obj_t *mileage_reading_3;
    lv_obj_t *voltage_3;
    lv_obj_t *odo_reading_3;
    lv_obj_t *coolant_temp_3;
    lv_obj_t *obj56;
    lv_obj_t *obj57;
    lv_obj_t *obj58;
    lv_obj_t *tyre_pressure_1;
    lv_obj_t *obj59;
    lv_obj_t *obj60;
    lv_obj_t *bottom_split_13;
    lv_obj_t *bottom_split_14;
    lv_obj_t *bottom_split_15;
    lv_obj_t *bottom_split_16;
    lv_obj_t *bottom_split_17;
    lv_obj_t *obj61;
    lv_obj_t *obj62;
    lv_obj_t *obj63;
    lv_obj_t *obj64;
    lv_obj_t *obj65;
    lv_obj_t *call_popup_1;
    lv_obj_t *obj66;
    lv_obj_t *obj67;
    lv_obj_t *call_status_1;
    lv_obj_t *call_name_lbl_1;
    lv_obj_t *obj68;
    lv_obj_t *obj69;
} objects_t;

extern objects_t objects;

void create_screen_lock();
void tick_screen_lock();

void create_screen_main();
void tick_screen_main();

void create_screen_nav();
void tick_screen_nav();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/