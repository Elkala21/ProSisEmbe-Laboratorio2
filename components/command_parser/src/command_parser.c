#include "command_parser.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define DECIMAL_BASE        10
#define RGB_PREFIX          "RGB="
#define RGB_PREFIX_LEN      (sizeof(RGB_PREFIX) - 1)
#define RGB_COMPONENT_COUNT 3

typedef struct {
    const char     *name;
    command_type_t  type;
} simple_command_t;

typedef struct {
    char              letter;
    command_channel_t channel;
} channel_prefix_t;

static const simple_command_t simple_commands[] = {
    {"STATUS",  COMMAND_STATUS  },
    {"HELP",    COMMAND_HELP    },
    {"HISTORY", COMMAND_HISTORY },
};

static const channel_prefix_t channel_prefixes[] = {
    {'R', COMMAND_CHANNEL_RED   },
    {'G', COMMAND_CHANNEL_GREEN },
    {'B', COMMAND_CHANNEL_BLUE  },
};

/* Expected character right after each RGB value, commas, then end of line */
static const char rgb_separators[RGB_COMPONENT_COUNT] = {',', ',', '\0'};

/*
 * Parses a decimal 0-255 number at the start of text. On success, *end points
 * to the first character after the digits so the caller can check what follows.
 */
static command_parser_err_t parse_byte(const char *text, uint8_t *value, const char **end)
{
    /*
     * isdigit: nonzero if the char is '0'-'9'. Requiring a digit first rejects
     * what strtol would accept (leading spaces, '+', '-') and empty input, so
     * the number can never be negative. The unsigned char cast is required:
     * passing a negative char to isdigit is undefined behavior.
     */
    if (isdigit((unsigned char)text[0]) == 0) {
        return COMMAND_PARSE_INVALID_FORMAT;
    }

    /*
     * strtol instead of atoi: atoi can't report errors ("abc" returns 0, like
     * "0") and overflows with undefined behavior. strtol saturates at LONG_MAX
     * and reports where it stopped reading, so the caller can validate what
     * follows the number ('\0' for R=, ',' for RGB=).
     */
    char *digits_end;
    long number = strtol(text, &digits_end, DECIMAL_BASE);

    if (number > UINT8_MAX) {
        return COMMAND_PARSE_OUT_OF_RANGE;
    }

    *value  = (uint8_t)number;
    *end    = digits_end;
    return COMMAND_PARSE_OK;
}

/* Maps a prefix letter to its channel; false if it isn't R, G or B */
static bool find_channel(char letter, command_channel_t *channel)
{
    size_t count = sizeof(channel_prefixes) / sizeof(channel_prefixes[0]);

    for (size_t i = 0; i < count; i++) {
        if (channel_prefixes[i].letter == letter) {
            *channel = channel_prefixes[i].channel;
            return true;
        }
    }

    return false;
}

/* Parses "R=<0-255>", "G=<0-255>", "B=<0-255>"; UNKNOWN if line is none of them */
static command_parser_err_t parse_set_channel(const char *line, command_t *cmd)
{
    command_channel_t channel;

    if ((find_channel(line[0], &channel) == false) || (line[1] != '=')) {
        return COMMAND_PARSE_UNKNOWN;
    }

    uint8_t value;
    const char *end;

    command_parser_err_t result = parse_byte(&line[2], &value, &end);
    if (result != COMMAND_PARSE_OK) {
        return result;
    }

    if (*end != '\0') {
        return COMMAND_PARSE_INVALID_FORMAT;
    }

    cmd->type                       = COMMAND_SET_CHANNEL;
    cmd->params.set_channel.channel = channel;
    cmd->params.set_channel.value   = value;

    return COMMAND_PARSE_OK;
}

static command_parser_err_t parse_set_rgb(const char *line, command_t *cmd)
{
    /* strncmp checks only the prefix; strcmp would require the whole line to match */
    if (strncmp(line, RGB_PREFIX, RGB_PREFIX_LEN) != 0) {
        return COMMAND_PARSE_UNKNOWN;
    }

    uint8_t values[RGB_COMPONENT_COUNT];
    const char *cursor = &line[RGB_PREFIX_LEN];

    for (size_t i = 0; i < RGB_COMPONENT_COUNT; i++) {
        const char *end;

        command_parser_err_t result = parse_byte(cursor, &values[i], &end);
        if (result != COMMAND_PARSE_OK) {
            return result;
        }

        if(*end != rgb_separators[i]) {
            return COMMAND_PARSE_INVALID_FORMAT;
        }

        cursor = end + 1;
    }

    cmd->type                   = COMMAND_SET_RGB;
    cmd->params.set_rgb.red     = values[0];
    cmd->params.set_rgb.green   = values[1];
    cmd->params.set_rgb.blue    = values[2];

    return COMMAND_PARSE_OK;
}

static bool parse_simple_command(const char *line, command_t *cmd)
{
    size_t count = sizeof(simple_commands) / sizeof(simple_commands[0]);

    for (size_t i = 0; i < count; i++) {
        /*
         * strcmp compares the text char by char and returns 0 when equal.
         * == would compare the pointers (addresses), not the contents.
         */
        if (strcmp(line, simple_commands[i].name) == 0) {
            cmd->type = simple_commands[i].type;
            return true;
        }
    }

    return false;
}

command_parser_err_t command_parser_parse(const char *line, command_t *cmd)
{
    if ((line == NULL) || (cmd == NULL)) {
        return COMMAND_PARSE_INVALID_ARG;
    }

    if (parse_simple_command(line, cmd) == true) {
        return COMMAND_PARSE_OK;
    }

    command_parser_err_t result = parse_set_channel(line, cmd);
    if (result != COMMAND_PARSE_UNKNOWN) return result;

    result = parse_set_rgb(line,cmd);
    if (result != COMMAND_PARSE_UNKNOWN) return result;

    return COMMAND_PARSE_UNKNOWN;
}

const char *command_parser_result_to_str(command_parser_err_t result)
{
    switch (result) {
        case COMMAND_PARSE_OK:              return "ok";
        case COMMAND_PARSE_INVALID_ARG:     return "internal error (invalid argument)";
        case COMMAND_PARSE_UNKNOWN:         return "unknown command";
        case COMMAND_PARSE_INVALID_FORMAT:  return "invalid format";
        case COMMAND_PARSE_OUT_OF_RANGE:    return "value out of range (0-255)";
        default:                            return "unknown error";
    }
}