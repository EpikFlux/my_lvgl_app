/* uart_link.c  -  ESP32-S3 (ESP-IDF 5.x) receiver for the STM32 serial link.
 * Add to your UI project. Call uart_link_start(RX_GPIO, 115200) once from app_main(),
 * after the UI is running. Frames are passed to ui_vars_on_can() exactly like CAN frames.
 *
 * Frame (12 bytes): 0xA5 | id_lo | id_hi | 8 data bytes | xor of bytes 1..10
 */
#include <stdint.h>
#include <stdio.h>
#include "my_vars.h"            /* ui_vars_on_can() */

volatile uint32_t link_frames_ok  = 0;
volatile uint32_t link_frames_bad = 0;

/* Feed one received byte. Pure C, no hardware. */
void uart_link_feed(uint8_t b)
{
    static uint8_t buf[11];
    static uint8_t n = 0, inFrame = 0;

    if (!inFrame) {
        if (b == 0xA5) { inFrame = 1; n = 0; }
        return;
    }

    buf[n++] = b;
    if (n < 11) return;

    inFrame = 0;
    uint8_t x = 0;
    for (int i = 0; i < 10; i++) x ^= buf[i];

    if (x == buf[10]) {
        uint32_t id = (uint32_t)(buf[0] | (buf[1] << 8));
        ui_vars_on_can(id, &buf[2], 8);
        link_frames_ok++;
    } else {
        link_frames_bad++;
        /* Resync: a real header (0xA5) may be inside the bytes we just consumed.
         * Restart the frame from the first 0xA5 found and keep the bytes after it. */
        for (int k = 0; k < 11; k++) {
            if (buf[k] == 0xA5) {
                n = (uint8_t)(10 - k);
                for (int j = 0; j < n; j++) buf[j] = buf[k + 1 + j];
                inFrame = 1;
                break;
            }
        }
    }
}

#ifndef HOST_TEST
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LINK_UART  UART_NUM_1

static void link_task(void *arg)
{
    uint8_t buf[64];
    uint32_t last = 0;

    while (1) {
        int n = uart_read_bytes(LINK_UART, buf, sizeof buf, pdMS_TO_TICKS(20));
        for (int i = 0; i < n; i++) uart_link_feed(buf[i]);

        uint32_t now = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
        // if (now - last >= 1000) {
        //     last = now;
        //     printf("uart_link ok=%lu bad=%lu\n", (unsigned long)link_frames_ok, (unsigned long)link_frames_bad);
        // }
    }
}

void uart_link_start(int rx_gpio, int baud)
{
    uart_config_t cfg = {
        .baud_rate  = baud,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,        /* ESP-IDF 5.x. On 4.4 use UART_SCLK_APB */
    };
    uart_driver_install(LINK_UART, 1024, 0, 0, NULL, 0);
    uart_param_config(LINK_UART, &cfg);
    uart_set_pin(LINK_UART, UART_PIN_NO_CHANGE, rx_gpio, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    xTaskCreate(link_task, "uart_link", 4096, NULL, 5, NULL);
}
#endif
