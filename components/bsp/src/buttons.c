#include "buttons.h"
#include "bsp_config.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdbool.h>

static bool initialized = false;

typedef struct {
    const gpio_num_t    gpio;
    bool                raw;
    bool                stable;
    TickType_t          last_change;
} button_t;

static button_t buttons[BUTTON_COUNT] = {
    [BUTTON_1] = {.gpio = BSP_BUTTON_1_GPIO},
    [BUTTON_2] = {.gpio = BSP_BUTTON_2_GPIO},
    [BUTTON_3] = {.gpio = BSP_BUTTON_3_GPIO},
};

static esp_err_t button_configuration(buttons_id_t button_i)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << buttons[button_i].gpio,
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };

    return gpio_config(&cfg);
}

static bool button_read_raw(buttons_id_t button_i)
{
    return gpio_get_level(buttons[button_i].gpio) == 0;
}

esp_err_t buttons_init(void)
{
    if (initialized == true) {
        return ESP_OK;
    }

    esp_err_t err;

    for (buttons_id_t button_i = 0; button_i < BUTTON_COUNT; button_i++) {
        err = button_configuration(button_i);
        if (err != ESP_OK) return err;

        buttons[button_i].raw           = button_read_raw(button_i);
        buttons[button_i].stable        = buttons[button_i].raw;
        buttons[button_i].last_change   = xTaskGetTickCount();
    }

    initialized = true;

    return ESP_OK;
}

esp_err_t buttons_was_pressed(buttons_id_t button_i, bool *pressed)
{
    if (initialized == false) {
        return ESP_ERR_INVALID_STATE;
    }

    if ((button_i >= BUTTON_COUNT) || (pressed == NULL)) {
        return ESP_ERR_INVALID_ARG;
    }

    *pressed = false;

    button_t *btn   = &buttons[button_i];
    bool raw        = button_read_raw(button_i);
    TickType_t now  = xTaskGetTickCount();

    if (raw != btn->raw) {
        btn->raw         = raw;
        btn->last_change = now;
        return ESP_OK;
    }

    if ((raw != btn->stable) && ((now - btn->last_change) >= pdMS_TO_TICKS(BSP_BUTTON_DEBOUNCE_MS))) {
        btn->stable = raw;

        if (btn->stable == true) {
            *pressed = true;
        }
    }

    return ESP_OK;
}