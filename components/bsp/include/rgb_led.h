#ifndef RGB_LED_H
#define RGB_LED_H

#include "esp_err.h"
#include <stdint.h>

typedef enum{
    RGB_LED_COLOR_RED,
    RGB_LED_COLOR_GREEN,
    RGB_LED_COLOR_BLUE,
    RGB_LED_COLOR_COUNT
}rgb_led_color_t;

esp_err_t rgb_led_init(void);
esp_err_t rgb_led_set(uint8_t red_brightness, uint8_t green_brightness, uint8_t blue_brightness);

#endif /* RGB_LED_H */