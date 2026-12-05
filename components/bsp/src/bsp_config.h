#ifndef BSP_CONFIG_H
#define BSP_CONFIG_H

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/uart.h"

/* Status LED: GPIO2 drives the on-board LED of the ESP32 DevKit */
#define BSP_STATUS_LED_GPIO                     GPIO_NUM_2

/*
 * RGB LED pins: reordered from the lab spec (R=14, G=13, B=12) to fit the
 * breadboard layout. GPIO12 is a strapping pin (flash voltage select): the
 * LED circuit must not pull it high during reset or the board won't boot.
 */
#define BSP_RGB_LED_COLOR_RED_GPIO              GPIO_NUM_13
#define BSP_RGB_LED_COLOR_GREEN_GPIO            GPIO_NUM_12
#define BSP_RGB_LED_COLOR_BLUE_GPIO             GPIO_NUM_14

#define BSP_RGB_LED_COLOR_RED_LEDC_CHANNEL      LEDC_CHANNEL_0
#define BSP_RGB_LED_COLOR_GREEN_LEDC_CHANNEL    LEDC_CHANNEL_1
#define BSP_RGB_LED_COLOR_BLUE_LEDC_CHANNEL     LEDC_CHANNEL_2

/* Low speed mode: the only LEDC mode available on every ESP32 variant */
#define BSP_RGB_LED_LEDC_SPEED_MODE             LEDC_LOW_SPEED_MODE
/* One timer shared by the three channels: all colors need the same frequency */
#define BSP_RGB_LED_LEDC_TIMER                  LEDC_TIMER_0
/* 5 kHz (lab spec): far above the ~100 Hz the eye can perceive as flicker */
#define BSP_RGB_LED_LEDC_FREQ_HZ                5000
/* 8 bits (lab spec): 256 duty steps, matching the 0-255 brightness range 1:1 */
#define BSP_RGB_LED_LEDC_RESOLUTION             LEDC_TIMER_8_BIT
#define BSP_RGB_LED_LEDC_DUTY_MAX               ((1U << BSP_RGB_LED_LEDC_RESOLUTION) - 1U)

/* 0 = common cathode, 1 = common anode (LEDC inverts the PWM output) */
#define BSP_RGB_LED_COMMON_ANODE                0

/*
 * Buttons: internal pull-up enabled and button wired between GPIO and GND,
 * so the pin reads 1 when released and 0 while pressed (active low).
 */
#define BSP_BUTTON_1_GPIO                       GPIO_NUM_17
#define BSP_BUTTON_2_GPIO                       GPIO_NUM_18
#define BSP_BUTTON_3_GPIO                       GPIO_NUM_19

/* 30 ms: longer than typical contact bounce (5-20 ms), short enough to feel instant */
#define BSP_BUTTON_DEBOUNCE_MS                  30

/* UART0: wired to the DevKit USB-serial chip, shared with console */
#define BSP_SERIAL_UART_NUM                     UART_NUM_0
/* 11520 (lab spec): same as the ESP-IDF console monitor */
#define BSP_SERIAL_BAUD_RATE                    115200
/* Must exced then 128-byte hardware FIFO (driver requirement)*/
#define BSP_SERIAL_RX_BUFFER_SIZE               256

#endif /* BSP_CONFIG_H */
