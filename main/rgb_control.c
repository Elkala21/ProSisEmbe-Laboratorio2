#include "rgb_control.h"
#include "rgb_led.h"
#include "esp_err.h"
#include <stdint.h>

typedef struct {
    uint8_t         brightness[RGB_LED_COLOR_COUNT];
    rgb_led_color_t selected;
} rgb_control_state_t;

static rgb_control_state_t state = {.selected = RGB_LED_COLOR_RED,};

static esp_err_t apply_state(const rgb_control_state_t *next)
{
    esp_err_t err = rgb_led_set(next->brightness[RGB_LED_COLOR_RED], next->brightness[RGB_LED_COLOR_GREEN], next->brightness[RGB_LED_COLOR_BLUE]);
    if (err!= ESP_OK) return err;

    state = *next;

    return ESP_OK;
}

esp_err_t rgb_control_change_brightness(int16_t delta)
{
    int32_t new_brightness_value = (int32_t)state.brightness[state.selected] + delta;

    if (new_brightness_value > UINT8_MAX) {
        new_brightness_value = UINT8_MAX;
    }

    if (new_brightness_value < 0) {
        new_brightness_value = 0;
    }

    rgb_control_state_t next = state;
    next.brightness[state.selected] = (uint8_t)new_brightness_value;

    return apply_state(&next);
}

esp_err_t rgb_control_set_channel(rgb_led_color_t channel, uint8_t value)
{
    if (channel >= RGB_LED_COLOR_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }

    rgb_control_state_t next = state;
    next.brightness[channel] = value;

    return apply_state(&next);
}

esp_err_t rgb_control_set_all(uint8_t red, uint8_t green, uint8_t blue)
{
    rgb_control_state_t next = state;
    next.brightness[RGB_LED_COLOR_RED]      = red;
    next.brightness[RGB_LED_COLOR_GREEN]    = green;
    next.brightness[RGB_LED_COLOR_BLUE]     = blue;

    return apply_state(&next);
}

void rgb_control_select_next_channel(void)
{
    state.selected = (state.selected + 1) % RGB_LED_COLOR_COUNT;
}

rgb_led_color_t rgb_control_get_selected_channel(void) {
    return state.selected;
}

uint8_t rgb_control_get_brightness(rgb_led_color_t channel)
{
    if (channel >= RGB_LED_COLOR_COUNT) {
        return 0;
    }

    return state.brightness[channel];
}