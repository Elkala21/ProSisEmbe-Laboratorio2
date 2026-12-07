#ifndef EVENT_LOG_H
#define EVENT_LOG_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    EVENT_LOG_OK,
    EVENT_LOG_ERR_INVALID_ARG,
    EVENT_LOG_ERR_INVALID_STATE,
    EVENT_LOG_ERR_NO_MEMORY,
} event_log_err_t;

typedef enum {
    EVENT_LOG_SOURCE_BUTTON,
    EVENT_LOG_SOURCE_UART,
    EVENT_LOG_SOURCE_COUNT,
} event_log_source_t;

typedef struct {
    uint32_t            timestamp_ms;
    event_log_source_t  source;
    uint8_t             red;
    uint8_t             green;
    uint8_t             blue;
} event_log_entry_t;

/* Allocates the initial storage; safe to call more than once */
event_log_err_t event_log_init(void);

/* Copies entry into the log, growing the storage when full */
event_log_err_t event_log_add(const event_log_entry_t *entry);

size_t event_log_count(void);

/* Copies the entry at index (0 = oldest) into *entry */
event_log_err_t event_log_get(size_t index, event_log_entry_t *entry);

/* Frees the storage; event_log_init() must be called again before reuse */
void event_log_deinit(void);

#endif /* EVENT_LOG_H */
