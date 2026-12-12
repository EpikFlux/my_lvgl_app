#ifndef EEZ_LVGL_UI_IMAGES_H
#define EEZ_LVGL_UI_IMAGES_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

extern const lv_img_dsc_t img_left_indicator;
extern const lv_img_dsc_t img_right_indicator;
extern const lv_img_dsc_t img_odometer;
extern const lv_img_dsc_t img_battery;
extern const lv_img_dsc_t img_coolant;
extern const lv_img_dsc_t img_fuel_gauge;
extern const lv_img_dsc_t img_lock;
extern const lv_img_dsc_t img_fuel_small;
extern const lv_img_dsc_t img_straight;
extern const lv_img_dsc_t img_turn_left;
extern const lv_img_dsc_t img_turn_right;
extern const lv_img_dsc_t img_turn_slight_left;
extern const lv_img_dsc_t img_turn_slight_right;
extern const lv_img_dsc_t img_turn_sharp_left;
extern const lv_img_dsc_t img_turn_sharp_right;
extern const lv_img_dsc_t img_u_turn_right;
extern const lv_img_dsc_t img_roundabout_right;
extern const lv_img_dsc_t img_flag;
extern const lv_img_dsc_t img_call;
extern const lv_img_dsc_t img_call_end;

#ifndef EXT_IMG_DESC_T
#define EXT_IMG_DESC_T
typedef struct _ext_img_desc_t {
    const char *name;
    const lv_img_dsc_t *img_dsc;
} ext_img_desc_t;
#endif

extern const ext_img_desc_t images[20];

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_IMAGES_H*/