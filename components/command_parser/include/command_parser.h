#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <stdint.h>

typedef enum {
    COMMAND_SET_CHANNEL,
    COMMAND_SET_RGB,
    COMMAND_STATUS,
    COMMAND_HELP,
    COMMAND_HISTORY,
} command_type_t;

typedef enum {
    COMMAND_CHANNEL_RED,
    COMMAND_CHANNEL_GREEN,
    COMMAND_CHANNEL_BLUE,
    COMMAND_CHANNEL_COUNT,
} command_channel_t;

typedef enum {
    COMMAND_PARSE_OK,
    COMMAND_PARSE_INVALID_ARG,
    COMMAND_PARSE_UNKNOWN,
    COMMAND_PARSE_INVALID_FORMAT,
    COMMAND_PARSE_OUT_OF_RANGE,
} command_parser_err_t;

/* Tagged union: only the params member matching type is valid */
typedef struct {
    command_type_t type;
    union {
        struct {
            command_channel_t   channel;
            uint8_t             value;
        } set_channel;
        struct {
            uint8_t red;
            uint8_t green;
            uint8_t blue;
        } set_rgb;
    } params;
} command_t;

command_parser_err_t command_parser_parse(const char *line, command_t *cmd);

/* Returns a short user-facing description; never NULL */
const char *command_parser_result_to_str(command_parser_err_t result);

#endif /* COMMAND_PARSER_H */