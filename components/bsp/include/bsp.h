#ifndef BSP_H
#define BSP_H

/**
 * @file bsp.h
 * @brief Board support package entry point.
 */

#include "esp_err.h"

/**
 * @brief Initialize all the board devices.
 *
 * Calls the init function of every BSP module. Stops at the first
 * failure and returns its error code.
 *
 * @return
 *      - ESP_OK if every device was initialized
 *      - Error code of the first device that failed to initialize
 */
esp_err_t bsp_init(void);

#endif /* BSP_H */