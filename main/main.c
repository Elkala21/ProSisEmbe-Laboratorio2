#include <stdio.h>
#include "bsp.h"
#include "status_led.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define STATUS_TOGGLE_PERIOD_MS 1000

void app_main(void)
{
    ESP_ERROR_CHECK(bsp_init());

    while (1)
    {
        status_led_toggle();
        vTaskDelay(pdMS_TO_TICKS(STATUS_TOGGLE_PERIOD_MS));
    }

}
