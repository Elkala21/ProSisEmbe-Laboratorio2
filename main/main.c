#include "bsp.h"
#include "status_led.h"
#include "rgb_led.h"
#include "buttons.h"
#include "rgb_control.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>

#define STATUS_TOGGLE_PERIOD_MS 1000
/* 10 ms = 1 FreeRTOS tick: fast enough to never miss a button press (~50 ms min) */
#define MAIN_LOOP_PERIOD_MS     10
#define BUTTON_BRIGHTNESS_STEP  15

/* Button roles defined by the lab spec; the BSP only knows buttons 1-3 */
#define BUTTON_CHANNEL_SELECT   BUTTON_1
#define BUTTON_BRIGHTNESS_UP    BUTTON_2
#define BUTTON_BRIGHTNESS_DOWN  BUTTON_3

/* static const char *const button_names[BUTTON_COUNT] = {
    [BUTTON_CHANNEL_SELECT]  = "channel select",
    [BUTTON_BRIGHTNESS_UP]   = "brightness up",
    [BUTTON_BRIGHTNESS_DOWN] = "brightness down",
}; */

static const char channel_letters[RGB_LED_COLOR_COUNT] = {
    [RGB_LED_COLOR_RED]     = 'R',
    [RGB_LED_COLOR_GREEN]   = 'G',
    [RGB_LED_COLOR_BLUE]    = 'B',
};

void app_main(void)
{
    ESP_ERROR_CHECK(bsp_init());

    TickType_t last_toggle = 0;

    while (1) {
        TickType_t now = xTaskGetTickCount();

        if ((now - last_toggle) >= pdMS_TO_TICKS(STATUS_TOGGLE_PERIOD_MS / 2)) {
            last_toggle = now;
            status_led_toggle();
        }

        for (buttons_id_t button_i = 0; button_i < BUTTON_COUNT; button_i++) {
            bool pressed;

            if ((buttons_was_pressed(button_i, &pressed) != ESP_OK) || (pressed == false)) {
                continue;
            }

            switch (button_i) {
                case BUTTON_CHANNEL_SELECT:
                    rgb_control_select_next_channel();
                    break;
                
                case BUTTON_BRIGHTNESS_UP:
                    rgb_control_change_brightness(BUTTON_BRIGHTNESS_STEP);
                    break;

                case BUTTON_BRIGHTNESS_DOWN:
                    rgb_control_change_brightness(-BUTTON_BRIGHTNESS_STEP);
                    break;

                default:
                    break;
            }

            rgb_led_color_t channel = rgb_control_get_selected_channel();
            printf("Channel %c | R=%u G=%u B=%u\n",
                channel_letters[channel], 
                rgb_control_get_brightness(RGB_LED_COLOR_RED),
                rgb_control_get_brightness(RGB_LED_COLOR_GREEN),
                rgb_control_get_brightness(RGB_LED_COLOR_BLUE)
            );
        }

        vTaskDelay(pdMS_TO_TICKS(MAIN_LOOP_PERIOD_MS));
    }
}
