#ifndef RGB_CONTROL_H
#define RGB_CONTROL_H

#include "rgb_led.h"
#include "esp_err.h"
#include <stdint.h>

void rgb_control_select_next_channel(void);

/* Adds delta to the selected channel, saturating at 0 and 255 */
esp_err_t rgb_control_change_brightness(int16_t delta);

rgb_led_color_t rgb_control_get_selected_channel(void);

uint8_t rgb_control_get_brightness(rgb_led_color_t channel);

#endif /* RGB_CONTROL_H */