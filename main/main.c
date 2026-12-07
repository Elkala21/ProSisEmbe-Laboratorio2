#include "bsp.h"
#include "status_led.h"
#include "rgb_led.h"
#include "buttons.h"
#include "rgb_control.h"
#include "serial_line.h"
#include "command_parser.h"
#include "event_log.h"
#include "app_status.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <stdbool.h>
#include <inttypes.h>

#define STATUS_TOGGLE_PERIOD_MS 1000
/* 10 ms = 1 FreeRTOS tick: fast enough to never miss a button press (~50 ms min) */
#define MAIN_LOOP_PERIOD_MS     10
#define BUTTON_BRIGHTNESS_STEP  15

/* Button roles defined by the lab spec; the BSP only knows buttons 1-3 */
#define BUTTON_CHANNEL_SELECT   BUTTON_1
#define BUTTON_BRIGHTNESS_UP    BUTTON_2
#define BUTTON_BRIGHTNESS_DOWN  BUTTON_3

typedef struct {
    const char *syntax;
    const char *description;
} help_entry_t;

static const help_entry_t help_entries[] = {
    {"R=<0-255>",       "Set red brightness"                 },
    {"G=<0-255>",       "Set green brightness"               },
    {"B=<0-255>",       "Set blue brightness"                },
    {"RGB=<r>,<g>,<b>", "Set all three channels"             },
    {"STATUS",          "Show the RGB state and system flags"},
    {"HELP",            "Show this help"                     },
    {"HISTORY",         "Show the event history"             },
};

static const char channel_letters[RGB_LED_COLOR_COUNT] = {
    [RGB_LED_COLOR_RED]     = 'R',
    [RGB_LED_COLOR_GREEN]   = 'G',
    [RGB_LED_COLOR_BLUE]    = 'B',
};

static const rgb_led_color_t command_channel_to_led[COMMAND_CHANNEL_COUNT] = {
    [COMMAND_CHANNEL_RED]   = RGB_LED_COLOR_RED,
    [COMMAND_CHANNEL_GREEN] = RGB_LED_COLOR_GREEN,
    [COMMAND_CHANNEL_BLUE]  = RGB_LED_COLOR_BLUE,
};

static const char *const event_source_names[EVENT_LOG_SOURCE_COUNT] = {
    [EVENT_LOG_SOURCE_BUTTON] = "BUTTON",
    [EVENT_LOG_SOURCE_UART]   = "UART",
};

static app_status_t status;

static const char *flag_to_str(unsigned int flag)
{
    if (flag == 1) {
        return "yes";
    }

    return "no";
}

static void print_history(void)
{
    size_t count = event_log_count();

    if (count == 0) {
        printf("History is empty\n");
        return;
    }

    printf("History (%u events):\n", (unsigned)count);
    for (size_t i = 0; i < count; i++) {
        event_log_entry_t entry;

        if (event_log_get(i, &entry) != EVENT_LOG_OK) {
            continue;
        }

        /*
         * PRIu32 (<inttypes.h>) expands to the right printf format for uint32_t on
         * this platform ("u" or "lu"), avoiding -Wformat warnings; adjacent string
         * literals are joined at compile time, e.g. "%8" "lu" -> "%8lu".
         */
        printf("  #%-3u [%8" PRIu32 " ms] %-6s R=%-3u G=%-3u B=%-3u\n",
               (unsigned)(i + 1),
               entry.timestamp_ms,
               event_source_names[entry.source],
               entry.red, entry.green, entry.blue);
    }
}

static void log_rgb_change(event_log_source_t source)
{
    if (status.history_available == 0) {
        return;
    }

    event_log_entry_t entry = {
        .timestamp_ms = (uint32_t)pdTICKS_TO_MS(xTaskGetTickCount()),
        .source       = source,
        .red          = rgb_control_get_brightness(RGB_LED_COLOR_RED),
        .green        = rgb_control_get_brightness(RGB_LED_COLOR_GREEN),
        .blue         = rgb_control_get_brightness(RGB_LED_COLOR_BLUE),
    };

    if (event_log_add(&entry) == EVENT_LOG_ERR_NO_MEMORY) {
        status.history_overflow = 1;
        printf("Warning: event not saved to history (out of memory)\n");
    }
}

static void print_help(void)
{
    size_t count = sizeof(help_entries) / sizeof(help_entries[0]);

    printf("\n");
    printf("Commands:\n");
    for (size_t i = 0; i < count; i++) {
        printf("    %-16s %s\n", help_entries[i].syntax, help_entries[i].description);
    }

    printf("Buttons:\n");
    printf("    1   Select channel (R -> G -> B)\n");
    printf("    2   Brightness +%d\n", BUTTON_BRIGHTNESS_STEP);
    printf("    3   Brightness -%d\n", BUTTON_BRIGHTNESS_STEP);
}

static void print_rgb_state(void)
{
    printf("Channel %c | R=%u G=%u B=%u\n",
            channel_letters[rgb_control_get_selected_channel()],
            rgb_control_get_brightness(RGB_LED_COLOR_RED),
            rgb_control_get_brightness(RGB_LED_COLOR_GREEN),
            rgb_control_get_brightness(RGB_LED_COLOR_BLUE));
}

static void print_status(unsigned int previous_command_ok)
{
    print_rgb_state();
    printf("History available : %s\n", flag_to_str(status.history_available));
    printf("History overflow  : %s\n", flag_to_str(status.history_overflow));
    printf("Last command OK   : %s\n", flag_to_str(previous_command_ok));
    printf("LED update error  : %s\n", flag_to_str(status.led_update_error));
}

static void print_welcome(void)
{
    printf("\n");
    printf("#################################################\n");
    printf("# INSTITUTO TECNOLOGICO DEL ESTADO DE CHIHUAHUA #\n");
    printf("#                                               #\n");
    printf("#      PROGRAMACION PARA SISTEMAS EMBEBIDOS     #\n");
    printf("#      PRACTICA 2                               #\n");
    printf("#      ESP32 RGB LED brightness control         #\n");
    printf("#                                               #\n");
    printf("#################################################\n");
    printf("#                                               #\n");
    printf("#  Alumno: Elian Emmanuel Lopez Calahorra       #\n");
    printf("#  Numero de control: 23060153                  #\n");
    printf("#                                               #\n");
    printf("#################################################\n");

    print_help();
    printf("\n");
    print_rgb_state();
}

/* Logs and prints the new RGB state; returns false and prints the error if the LED could not be updated */
static bool report_rgb_result(esp_err_t err, event_log_source_t source)
{
    status.led_update_error = (err != ESP_OK);

    if (err != ESP_OK) {
        printf("Error: could not update the LED (%s)\n", esp_err_to_name(err));
        return false;
    }

    log_rgb_change(source);
    print_rgb_state();
    return true;
}

static void handle_line(const char *line)
{
    command_t cmd;
    command_parser_err_t result = command_parser_parse(line, &cmd);

    if (result != COMMAND_PARSE_OK) {
        status.last_command_ok = 0;
        printf("Error: %s: \"%s\". Type HELP for list of commands\n",
               command_parser_result_to_str(result), line);
        return;
    }

    unsigned int previous_command_ok = status.last_command_ok;
    status.last_command_ok = 1;

    switch (cmd.type) {
        case COMMAND_SET_CHANNEL:
            status.last_command_ok = report_rgb_result(rgb_control_set_channel(
                command_channel_to_led[cmd.params.set_channel.channel],
                cmd.params.set_channel.value), EVENT_LOG_SOURCE_UART);
            break;

        case COMMAND_SET_RGB:
            status.last_command_ok = report_rgb_result(rgb_control_set_all(
                cmd.params.set_rgb.red,
                cmd.params.set_rgb.green,
                cmd.params.set_rgb.blue), EVENT_LOG_SOURCE_UART);
            break;

        case COMMAND_STATUS:
        printf("\n");
            print_status(previous_command_ok);
            break;

        case COMMAND_HELP:
            print_help();
            break;

        case COMMAND_HISTORY:
            print_history();
            break;

        default:
            break;
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(bsp_init());

    status.history_available = (event_log_init() == EVENT_LOG_OK);
    if (status.history_available == 0) {
        printf("Warning: history unavailable (out of memory)\n");
    }

    print_welcome();

    TickType_t last_toggle = 0;
    char line[SERIAL_LINE_MAX_LEN + 1];

    while (1) {
        TickType_t now = xTaskGetTickCount();

        if ((now - last_toggle) >= pdMS_TO_TICKS(STATUS_TOGGLE_PERIOD_MS / 2)) {
            last_toggle = now;
            status_led_toggle();
        }

        for (buttons_id_t button_i = 0; button_i < BUTTON_COUNT; button_i++) {
            bool pressed;

            if ((buttons_was_pressed(button_i, &pressed) != ESP_OK) || (pressed == false)) {
                continue;
            }

            switch (button_i) {
                case BUTTON_CHANNEL_SELECT:
                    rgb_control_select_next_channel();
                    print_rgb_state();
                    break;

                case BUTTON_BRIGHTNESS_UP:
                    (void)report_rgb_result(rgb_control_change_brightness(BUTTON_BRIGHTNESS_STEP), EVENT_LOG_SOURCE_BUTTON);
                    break;

                case BUTTON_BRIGHTNESS_DOWN:
                    (void)report_rgb_result(rgb_control_change_brightness(-BUTTON_BRIGHTNESS_STEP), EVENT_LOG_SOURCE_BUTTON);
                    break;

                default:
                    break;
            }
        }

        bool line_ready;
        esp_err_t err = serial_line_read(line, sizeof(line), &line_ready);

        if (err == ESP_ERR_INVALID_SIZE) {
            status.last_command_ok = 0;
            printf("Error: line too long (max %d characters)\n", SERIAL_LINE_MAX_LEN);
        }

        if ((err == ESP_OK) && (line_ready == true)) {
            handle_line(line);
        }

        vTaskDelay(pdMS_TO_TICKS(MAIN_LOOP_PERIOD_MS));
    }
}
