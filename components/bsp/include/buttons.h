#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdbool.h>
#include "esp_err.h"

typedef enum {
    BUTTON_1,
    BUTTON_2,
    BUTTON_3,
    BUTTON_COUNT,
} buttons_id_t;

/* Safe to call more than once: returns ESP_OK if already initialized */
esp_err_t buttons_init(void);

/*
 * Must be polled periodically: debounce runs inside this call.
 * Sets *pressed to true only once per press (released -> pressed transition).
 */
esp_err_t buttons_was_pressed(buttons_id_t button, bool *pressed);

#endif /* BUTTONS_H */