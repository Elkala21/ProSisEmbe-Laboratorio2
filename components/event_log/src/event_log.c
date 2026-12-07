#include "event_log.h"
#include <stdlib.h>
#include <stddef.h>

#define EVENT_LOG_INITIAL_CAPACITY 4

typedef struct {
    event_log_entry_t  *entries;
    size_t              count;
    size_t              capacity;
} event_log_t;

static event_log_t history;

/* Doubles the capacity when full; on failure the stored entries stay untouched */
static event_log_err_t ensure_capacity(void)
{
    if (history.count < history.capacity) {
        return EVENT_LOG_OK;
    }

    if (history.capacity >= 8) {
        return EVENT_LOG_ERR_NO_MEMORY;
    }

    size_t new_capacity = history.capacity * 2;

    /*
     * realloc resizes the block, moving and copying it if it can't grow in place.
     * On failure it returns NULL and leaves the original block valid, so the result
     * goes to a temporary: assigning it straight to history.entries would overwrite
     * the only pointer to the old block, losing the history and leaking its memory.
     */
    event_log_entry_t *new_entries = realloc(history.entries, new_capacity * sizeof(*new_entries));
    if (new_entries == NULL) {
        return EVENT_LOG_ERR_NO_MEMORY;
    }

    history.entries  = new_entries;
    history.capacity = new_capacity;

    return EVENT_LOG_OK;
}

event_log_err_t event_log_init(void)
{
    if (history.entries != NULL) {
        return EVENT_LOG_OK;
    }

    /*
     * malloc reserves the given number of bytes on the heap and returns a pointer
     * to them, or NULL if there isn't enough free memory. 
     */
    event_log_entry_t *entries = malloc(EVENT_LOG_INITIAL_CAPACITY * sizeof(*entries));
    if (entries == NULL) {
        return EVENT_LOG_ERR_NO_MEMORY;
    }

    history.entries  = entries;
    history.count    = 0;
    history.capacity = EVENT_LOG_INITIAL_CAPACITY;

    return EVENT_LOG_OK;
}

event_log_err_t event_log_add(const event_log_entry_t *entry)
{
    if (history.entries == NULL) {
        return EVENT_LOG_ERR_INVALID_STATE;
    }

    if (entry == NULL) {
        return EVENT_LOG_ERR_INVALID_ARG;
    }

    event_log_err_t err = ensure_capacity();
    if (err != EVENT_LOG_OK) {
        return err;
    }

    history.entries[history.count] = *entry;
    history.count++;

    return EVENT_LOG_OK;
}

size_t event_log_count(void)
{
    return history.count;
}

event_log_err_t event_log_get(size_t index, event_log_entry_t *entry)
{
    if (history.entries == NULL) {
        return EVENT_LOG_ERR_INVALID_STATE;
    }

    if ((entry == NULL) || (index >= history.count)) {
        return EVENT_LOG_ERR_INVALID_ARG;
    }

    *entry = history.entries[index];
    return EVENT_LOG_OK;
}

void event_log_deinit(void)
{
    /* free returns the block to the heap; free(NULL) does nothing, so this is safe even if init failed */
    free(history.entries);

    /* A freed pointer must not be reused: NULL also marks the log as uninitialized */
    history.entries  = NULL;
    history.count    = 0;
    history.capacity = 0;
}