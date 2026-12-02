#include "bsp.h"
#include "esp_err.h"
#include "status_led.h"
#include "rgb_led.h"

esp_err_t bsp_init(void)
 {
    esp_err_t err;

    err = status_led_init();
    if (err != ESP_OK) return err;

    err = rgb_led_init();
    if (err != ESP_OK) return err;

    return err;
}
