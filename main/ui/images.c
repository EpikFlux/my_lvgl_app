#include "images.h"

const ext_img_desc_t images[20] = {
    { "left_indicator", &img_left_indicator },
    { "right_indicator", &img_right_indicator },
    { "odometer", &img_odometer },
    { "battery", &img_battery },
    { "coolant", &img_coolant },
    { "fuel_gauge", &img_fuel_gauge },
    { "lock", &img_lock },
    { "fuel_small", &img_fuel_small },
    { "straight", &img_straight },
    { "turn_left", &img_turn_left },
    { "turn_right", &img_turn_right },
    { "turn_slight_left", &img_turn_slight_left },
    { "turn_slight_right", &img_turn_slight_right },
    { "turn_sharp_left", &img_turn_sharp_left },
    { "turn_sharp_right", &img_turn_sharp_right },
    { "u_turn_right", &img_u_turn_right },
    { "roundabout_right", &img_roundabout_right },
    { "flag", &img_flag },
    { "call", &img_call },
    { "call_end", &img_call_end },
};