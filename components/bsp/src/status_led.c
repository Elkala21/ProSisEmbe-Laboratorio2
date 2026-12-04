#include "status_led.h"
#include "bsp_config.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include <stdbool.h>

static bool level = false;
static bool initialized = false;

static esp_err_t led_configuration(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << BSP_STATUS_LED_GPIO,
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE
    };

    return gpio_config(&cfg);
}

esp_err_t status_led_init(void)
{
    esp_err_t err;

    if (initialized == true) {
        return ESP_OK;
    }

    err = gpio_set_level(BSP_STATUS_LED_GPIO, level);
    if (err != ESP_OK) return err;

    err = led_configuration();
    if (err != ESP_OK) return err;

    initialized = true;

    return err;
}

esp_err_t status_led_toggle(void)
{
    if (initialized == false) {
        return ESP_ERR_INVALID_STATE;
    }

    level = !level;

    return gpio_set_level(BSP_STATUS_LED_GPIO, level);
}