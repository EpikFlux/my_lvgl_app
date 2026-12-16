#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "waveshare_rgb_lcd_port.h"

#include "ui.h"
#include "my_vars.h"
#include "call_vars.h"
#include "uart_link.h"

/* RS485 receive pin from the STM32. Keep the value that works on your board (43 or 44). */
#define LINK_RX_GPIO   GPIO_NUM_43
#define LINK_BAUD      115200
#define UI_PERIOD_MS   33

static void eez_ui_task(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();

    while (1)
    {
        if (esp_lv_adapter_lock(-1) == ESP_OK)
        {
            ui_vars_poll();   /* copy received data into the EEZ variables */
            ui_call_poll();
            ui_tick();        /* let the EEZ flow engine update the screens */
            esp_lv_adapter_unlock();
        }
        vTaskDelayUntil(&last, pdMS_TO_TICKS(UI_PERIOD_MS));   /* steady 30 Hz */
    }
}

void app_main(void)
{
    /* The log output shares the RS485 pins, so keep the console quiet */
    esp_log_level_set("*", ESP_LOG_NONE);

    const esp_lv_adapter_rotation_t rotation = ESP_LV_ADAPTER_ROTATE_0;
    const esp_lv_adapter_tear_avoid_mode_t tear_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_DEFAULT_RGB;

    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_touch_handle_t touch_handle = NULL;      /* required by the init call, unused (no touch) */

    /* 1. LCD hardware and backlight */
    ESP_ERROR_CHECK(waveshare_esp32_s3_rgb_lcd_init(tear_mode, rotation, &panel_handle, &touch_handle));
    ESP_ERROR_CHECK(waveshare_rgb_lcd_backlight_on());
    (void)touch_handle;

    /* 2. LVGL adapter */
    esp_lv_adapter_config_t adapter_config = ESP_LV_ADAPTER_DEFAULT_CONFIG();
    adapter_config.task_stack_size = 12 * 1024;
    adapter_config.stack_in_psram  = true;
    ESP_ERROR_CHECK(esp_lv_adapter_init(&adapter_config));

    esp_lv_adapter_display_config_t disp_config =
        ESP_LV_ADAPTER_DISPLAY_RGB_DEFAULT_CONFIG(panel_handle, NULL, EXAMPLE_LCD_H_RES, EXAMPLE_LCD_V_RES, rotation);
    disp_config.profile.use_psram = true;

    lv_display_t *disp = esp_lv_adapter_register_display(&disp_config);
    ESP_ERROR_CHECK(disp ? ESP_OK : ESP_FAIL);       /* unlike assert(), this is never compiled out */

    ESP_ERROR_CHECK(esp_lv_adapter_start());

    /* 3. EEZ variables and UI */
    ESP_ERROR_CHECK(esp_lv_adapter_lock(-1));
    ui_vars_init();
    ui_call_init();
    ui_init();
    esp_lv_adapter_unlock();

    /* 4. Receive data from the STM32, then start the UI update task */
    uart_link_start(LINK_RX_GPIO, LINK_BAUD);
    xTaskCreate(eez_ui_task, "eez_ui_task", 8192, NULL, 5, NULL);
}