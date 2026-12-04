#include "rgb_control.h"
#include "rgb_led.h"
#include "esp_err.h"
#include <stdint.h>

typedef struct {
    uint8_t         brightness[RGB_LED_COLOR_COUNT];
    rgb_led_color_t selected;
} rgb_control_state_t;

static rgb_control_state_t state = {.selected = RGB_LED_COLOR_RED,};

void rgb_control_select_next_channel(void)
{
    state.selected = (state.selected + 1) % RGB_LED_COLOR_COUNT;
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

    esp_err_t err = rgb_led_set(next.brightness[RGB_LED_COLOR_RED], next.brightness[RGB_LED_COLOR_GREEN], next.brightness[RGB_LED_COLOR_BLUE]);
    if (err!= ESP_OK) return err;

    state = next;

    return ESP_OK;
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