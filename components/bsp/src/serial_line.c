#include "serial_line.h"
#include "bsp_config.h"
#include "esp_err.h"
#include "driver/uart.h"
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static bool initialized = false;

typedef struct {
    char    buffer[SERIAL_LINE_MAX_LEN + 1];
    size_t  length;
    bool    overflow;
} serial_line_rx_t;

/* Line under construction: persists across calls until a terminator arrives */
static serial_line_rx_t rx;

/* Terminals send BS (0x08) or DEL (0x7F) for the Backspace key, depending on their settings */
static bool is_backspace(char c)
{
    return (c == '\b') || (c == 0x7F);
}

static bool is_line_end(char c)
{
    return (c == '\r') || (c == '\n');
}

/* Removes the last char of the line; ignored on an empty line */
static void rx_remove_last_char(void)
{
    if (rx.length == 0) {
        return;
    }

    rx.length--;
}

/* Adds c to the line; once full, flags overflow and drops the rest of the line */
static void rx_append_char(char c)
{
    if (rx.length >= SERIAL_LINE_MAX_LEN) {
        rx.overflow = true;
        return;
    }

    rx.buffer[rx.length] = c;
    rx.length++;
}

/* Delivers the completed line to the caller and resets rx for the next one */
static esp_err_t rx_finish_line(char *line, bool *ready)
{
    if (rx.overflow == true) {
        rx.length   = 0;
        rx.overflow = false;
        return ESP_ERR_INVALID_SIZE;
    }

    rx.buffer[rx.length] = '\0';
    memcpy(line, rx.buffer, rx.length + 1);
    rx.length = 0;

    *ready = true;
    return ESP_OK;
}

static esp_err_t uart_configuration(void)
{
    uart_config_t cfg = {
        .baud_rate  = BSP_SERIAL_BAUD_RATE,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    esp_err_t err = uart_param_config(BSP_SERIAL_UART_NUM, &cfg);
    if (err != ESP_OK) return err;

    return uart_driver_install(BSP_SERIAL_UART_NUM, BSP_SERIAL_RX_BUFFER_SIZE, 0, 0, NULL, 0);
}

esp_err_t serial_line_init(void)
{
    if (initialized == true) {
        return ESP_OK;
    }

    esp_err_t err = uart_configuration();
    if (err != ESP_OK) return err;

    initialized = true;
    return ESP_OK;
}

esp_err_t serial_line_read(char *line, size_t size, bool *ready)
{
    if (initialized == false) {
        return ESP_ERR_INVALID_STATE;
    }

    if ((line == NULL) || (ready == NULL) || (size < (SERIAL_LINE_MAX_LEN + 1))) {
        return ESP_ERR_INVALID_ARG;
    }

    *ready = false;

    uint8_t c;
    while (uart_read_bytes(BSP_SERIAL_UART_NUM, &c, 1, 0) == 1) {
        if (is_backspace((char)c) == true) {
            rx_remove_last_char();
            continue;
        }

        if (is_line_end((char)c) == false) {
            rx_append_char((char)c);
            continue;
        }

        /* Empty line: either a bare Enter or the LF of a CRLF pair */
        if ((rx.length == 0) && (rx.overflow == false)) {
            continue;
        }

        return rx_finish_line(line, ready);
    }

    return ESP_OK;
}
