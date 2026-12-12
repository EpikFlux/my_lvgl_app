#include <assert.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "waveshare_rgb_lcd_port.h"

#include "ui.h"
#include "my_vars.h"
#include "call_vars.h"

static const char *TAG = "MY_APP";

static void eez_ui_task(void *arg)
{
    (void)arg;

    while (1)
    {
        if (esp_lv_adapter_lock(-1) == ESP_OK)
        {

            ui_vars_poll();
            ui_call_poll();
            ui_tick();

            esp_lv_adapter_unlock();
        }

        vTaskDelay(pdMS_TO_TICKS(33));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Initializing Waveshare LCD");

    const esp_lv_adapter_rotation_t rotation =
        ESP_LV_ADAPTER_ROTATE_0;

    const esp_lv_adapter_tear_avoid_mode_t tear_mode =
        ESP_LV_ADAPTER_TEAR_AVOID_MODE_DEFAULT_RGB;

    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_touch_handle_t touch_handle = NULL;

    // 1. Initialize LCD hardware
    ESP_ERROR_CHECK(waveshare_esp32_s3_rgb_lcd_init(
        tear_mode,
        rotation,
        &panel_handle,
        &touch_handle));

    // 2. Turn on LCD backlight
    ESP_ERROR_CHECK(waveshare_rgb_lcd_backlight_on());

    // 3. Initialize LVGL adapter
    esp_lv_adapter_config_t adapter_config =
        ESP_LV_ADAPTER_DEFAULT_CONFIG();

    adapter_config.task_stack_size = 12 * 1024;
    adapter_config.stack_in_psram = true;

    ESP_ERROR_CHECK(esp_lv_adapter_init(&adapter_config));

    // 4. Register LCD display
    esp_lv_adapter_display_config_t disp_config =
        ESP_LV_ADAPTER_DISPLAY_RGB_DEFAULT_CONFIG(
            panel_handle,
            NULL,
            EXAMPLE_LCD_H_RES,
            EXAMPLE_LCD_V_RES,
            rotation);

    disp_config.profile.use_psram = true;

    lv_display_t *disp =
        esp_lv_adapter_register_display(&disp_config);

    assert(disp != NULL);

    // 5. Start LVGL adapter
    ESP_ERROR_CHECK(esp_lv_adapter_start());

    // 6. Initialize EEZ variables and UI
    if (esp_lv_adapter_lock(-1) == ESP_OK)
    {
        ui_vars_init();
        ui_call_init();
        ui_init();
        esp_lv_adapter_unlock();
    }

    // 7. Start EEZ update task
    xTaskCreate(
        eez_ui_task,
        "eez_ui_task",
        8192,
        NULL,
        5,
        NULL);

    ESP_LOGI(TAG, "Starting LVGL widgets demo");

    ESP_LOGI(TAG, "EEZ UI started");
}
