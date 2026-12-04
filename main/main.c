#include "bsp.h"
#include "status_led.h"
#include "rgb_led.h"
#include "buttons.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>

#define STATUS_TOGGLE_PERIOD_MS 1000
/* 10 ms = 1 FreeRTOS tick: fast enough to never miss a button press (~50 ms min) */
#define MAIN_LOOP_PERIOD_MS 10

/* Button roles defined by the lab spec; the BSP only knows buttons 1-3 */
#define BUTTON_CHANNEL_SELECT   BUTTON_1
#define BUTTON_BRIGHTNESS_UP    BUTTON_2
#define BUTTON_BRIGHTNESS_DOWN  BUTTON_3

static const char *const button_names[BUTTON_COUNT] = {
    [BUTTON_CHANNEL_SELECT]  = "channel select",
    [BUTTON_BRIGHTNESS_UP]   = "brightness up",
    [BUTTON_BRIGHTNESS_DOWN] = "brightness down",
};

void app_main(void)
{
    ESP_ERROR_CHECK(bsp_init());

    rgb_led_color_t color = 0;
    TickType_t last_toggle = 0;

    while (1) {
        TickType_t now = xTaskGetTickCount();

        if ((now - last_toggle) >= pdMS_TO_TICKS(STATUS_TOGGLE_PERIOD_MS / 2)) {
            last_toggle = now;

            status_led_toggle();

            color = (color + 1) % 3;

            switch(color) {
                case RGB_LED_COLOR_RED:
                    rgb_led_set(255, 0, 0);
                    break;

                case RGB_LED_COLOR_GREEN:
                    rgb_led_set(0, 255, 0);
                    break;

                case RGB_LED_COLOR_BLUE:
                    rgb_led_set(0, 0, 255);
                    break;

                default:
                    rgb_led_set(0, 0, 0);
                    break;
            }
        }

        for (buttons_id_t button_i = 0; button_i < BUTTON_COUNT; button_i++) {
            bool pressed;

            if ((buttons_was_pressed(button_i, &pressed) == ESP_OK) && (pressed == true)) {
                printf("Button %d pressed (%s)\n", button_i + 1, button_names[button_i]);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(MAIN_LOOP_PERIOD_MS));
    }
}
