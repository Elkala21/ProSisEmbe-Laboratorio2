#ifndef STATUS_LED_H
#define STATUS_LED_H

#include "esp_err.h"

/* Safe to call more than once: returns ESP_OK if already initialized */
esp_err_t status_led_init(void);

/* Returns ESP_ERR_INVALID_STATE if status_led_init() has not been called */
esp_err_t status_led_toggle(void);

#endif /* STATUS_LED_H */
