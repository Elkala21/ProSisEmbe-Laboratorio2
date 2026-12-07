#ifndef APP_STATUS_H
#define APP_STATUS_H

/*
 * System status flags packed as 1-bit fields. unsigned int is the bit-field type
 * guaranteed by the C standard (uint8_t/uint16_t are compiler extensions).
 * Layout and bit order are compiler-defined, so this is for in-memory state only,
 * never for data sent over a link or mapped to hardware registers by hand.
 */
typedef struct {
    unsigned int history_available : 1;
    unsigned int history_overflow  : 1;
    unsigned int last_command_ok   : 1;
    unsigned int led_update_error  : 1;
} app_status_t;

#endif /* APP_STATUS_H */