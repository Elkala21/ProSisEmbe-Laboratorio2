#ifndef STATUS_LED_H
#define STATUS_LED_H

/**
 * @file status_led.h
 * @brief System status LED driver (on/off only, no PWM).
 */

#include "esp_err.h"

/**
 * @brief Configure the status LED pin as an output and turn the LED off.
 *
 * Safe to call more than once: if the LED is already initialized,
 * it does nothing and returns ESP_OK.
 *
 * @return
 *      - ESP_OK on success
 *      - Error code from the GPIO driver if the pin could not be configured
 */
esp_err_t status_led_init(void);

/**
 * @brief Invert the current state of the status LED (on -> off, off -> on).
 *
 * @return
 *      - ESP_OK on success
 *      - ESP_ERR_INVALID_STATE if status_led_init() has not been called
 *      - Error code from the GPIO driver if the pin could not be written
 */
esp_err_t status_led_toggle(void);

#endif /* STATUS_LED_H */
