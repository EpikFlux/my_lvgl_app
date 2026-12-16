idf_component_register(
    SRCS
        "my_lvgl_app.c"
        "my_vars.c"
        "../components/waveshare_rgb_lcd_port.c"
        "call_vars.c"
        "uart_link.c"
            

        # EEZ generated source files
        "ui/ui.c"
        "ui/screens.c"
        "ui/images.c"
        "ui/styles.c"

        # EEZ generated fonts
        "ui/ui_font_gear_120.c"
        "ui/ui_font_nav_64.c"
        "ui/ui_font_rajdhani_bold_120_speed.c"
        "ui/ui_font_speed_160_rajdhani_bold.c"
        "ui/ui_font_call_36.c"

        # EEZ generated images
        "ui/ui_image_battery.c"
        "ui/ui_image_coolant.c"
        "ui/ui_image_flag.c"
        "ui/ui_image_fuel_gauge.c"
        "ui/ui_image_fuel_small.c"
        "ui/ui_image_left_indicator.c"
        "ui/ui_image_lock.c"
        "ui/ui_image_odometer.c"
        "ui/ui_image_right_indicator.c"
        "ui/ui_image_roundabout_right.c"
        "ui/ui_image_straight.c"
        "ui/ui_image_turn_left.c"
        "ui/ui_image_turn_right.c"
        "ui/ui_image_turn_sharp_left.c"
        "ui/ui_image_turn_sharp_right.c"
        "ui/ui_image_turn_slight_left.c"
        "ui/ui_image_turn_slight_right.c"
        "ui/ui_image_u_turn_right.c"
        "ui/ui_image_call.c"
        "ui/ui_image_call_end.c"

    INCLUDE_DIRS
        "."
        "ui"
        "../components"
        
    REQUIRES
        eez-framework lvgl__lvgl
        
    PRIV_REQUIRES
        esp_timer
        esp_lvgl_adapter
        lvgl__lvgl
        esp_lcd
        esp_lcd_touch_gt911
        eez-framework
)

target_compile_definitions(${COMPONENT_LIB} PUBLIC
    EEZ_FOR_LVGL
)
