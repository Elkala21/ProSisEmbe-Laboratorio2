#include "rgb_led.h"
#include "esp_err.h"
#include "bsp_config.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    const   gpio_num_t      gpio;
    const   ledc_channel_t  ledc_channel;
    uint8_t                 brightness;
} rgb_led_channel_t;

static bool initialized = false;
static rgb_led_channel_t channels[RGB_LED_COLOR_COUNT] = {
    [RGB_LED_COLOR_RED]   = {.gpio = BSP_RGB_LED_COLOR_RED_GPIO,    .ledc_channel = BSP_RGB_LED_COLOR_RED_LEDC_CHANNEL,   .brightness = 0},
    [RGB_LED_COLOR_GREEN] = {.gpio = BSP_RGB_LED_COLOR_GREEN_GPIO,  .ledc_channel = BSP_RGB_LED_COLOR_GREEN_LEDC_CHANNEL, .brightness = 0},
    [RGB_LED_COLOR_BLUE]  = {.gpio = BSP_RGB_LED_COLOR_BLUE_GPIO,   .ledc_channel = BSP_RGB_LED_COLOR_BLUE_LEDC_CHANNEL,  .brightness = 0},
};

static esp_err_t timer_configuration(void)
{
    ledc_timer_config_t timer_cfg = {
        .speed_mode         = BSP_RGB_LED_LEDC_SPEED_MODE,
        .duty_resolution    = BSP_RGB_LED_LEDC_RESOLUTION,
        .timer_num          = BSP_RGB_LED_LEDC_TIMER,
        .freq_hz            = BSP_RGB_LED_LEDC_FREQ_HZ,
        .clk_cfg            = LEDC_AUTO_CLK,
    };

    return ledc_timer_config(&timer_cfg);
}

static esp_err_t channel_configuration(rgb_led_color_t led_i)
{
    ledc_channel_config_t channel_cfg = {
        .gpio_num   = channels[led_i].gpio,
        .speed_mode = BSP_RGB_LED_LEDC_SPEED_MODE,
        .channel    = channels[led_i].ledc_channel,
        .timer_sel  = BSP_RGB_LED_LEDC_TIMER,
        .duty       = 0,            //starts turned off
        .hpoint     = 0,
        .intr_type  = LEDC_INTR_DISABLE,
        .flags      = {
            .output_invert = BSP_RGB_LED_COMMON_ANODE,  /* invert PWM for common anode LEDs */
        },
    };

    return ledc_channel_config(&channel_cfg);
}

esp_err_t rgb_led_init(void)
{
    esp_err_t err = ESP_OK;

    if (initialized == true) {
        return ESP_OK;
    }

    err = timer_configuration();
    if (err != ESP_OK) return err;

    for (rgb_led_color_t led_i = 0; led_i < RGB_LED_COLOR_COUNT; led_i++) {
        err = channel_configuration(led_i);
        if (err != ESP_OK) return err;
    }

    initialized = true;

    return err;
}

esp_err_t rgb_led_set(uint8_t red_brightness, uint8_t green_brightness, uint8_t blue_brightness)
{
    if (initialized == false) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = ESP_OK;

    uint8_t requested_brightness[RGB_LED_COLOR_COUNT] = {
        [RGB_LED_COLOR_RED]   = red_brightness,
        [RGB_LED_COLOR_GREEN] = green_brightness,
        [RGB_LED_COLOR_BLUE]  = blue_brightness
    };

    for (rgb_led_color_t led_i = 0; led_i < RGB_LED_COLOR_COUNT; led_i++) {
        uint32_t duty = ((uint32_t)requested_brightness[led_i] * BSP_RGB_LED_LEDC_DUTY_MAX) / 255U;

        err = ledc_set_duty(BSP_RGB_LED_LEDC_SPEED_MODE, channels[led_i].ledc_channel, duty);
        if (err != ESP_OK) return err;

        err = ledc_update_duty(BSP_RGB_LED_LEDC_SPEED_MODE, channels[led_i].ledc_channel);
        if (err != ESP_OK) return err;

        channels[led_i].brightness = requested_brightness[led_i];
    }

    return err;
}