#include <stdio.h>
#include <stdint.h>
#include "bsp.h"
#include "status_led.h"
#include "rgb_led.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define STATUS_TOGGLE_PERIOD_MS 1000

void app_main(void)
{
    ESP_ERROR_CHECK(bsp_init());

    while (1)
    {
        

        status_led_toggle();

        static rgb_led_color_t color = 0;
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
        vTaskDelay(pdMS_TO_TICKS(STATUS_TOGGLE_PERIOD_MS));
    }

}
