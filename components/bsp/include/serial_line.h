#ifndef SERIAL_LINE_H
#define SERIAL_LINE_H

#include "esp_err.h"
#include <stddef.h>
#include <stdbool.h>

/* 64: longest valid command is "RGB=255,255,255" (15 chars); leaves room for typos */
#define SERIAL_LINE_MAX_LEN 64

/* Safe to call more than once: returns ESP_OK if already initialized */
esp_err_t serial_line_init(void);

/*
 * Non-blocking: must be polled. Sets *ready to true when a full line arrives,
 * copying it to line without the line terminator. size must be at least
 * SERIAL_LINE_MAX_LEN + 1. Returns ESP_ERR_INVALID_SIZE (and discards the line)
 * if it was longer than SERIAL_LINE_MAX_LEN.
 */
esp_err_t serial_line_read(char *line, size_t size, bool *ready);

#endif /* SERIAL_LINE_H */