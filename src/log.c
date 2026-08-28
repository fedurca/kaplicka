#include "log.h"
#include "tusb.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define LOG_QUEUE_LINES 16
#define LOG_LINE_MAX 192

static char log_queue[LOG_QUEUE_LINES][LOG_LINE_MAX];
static uint8_t log_head;
static uint8_t log_tail;

static void log_enqueue(const char *line) {
    uint8_t next = (uint8_t)((log_head + 1u) % LOG_QUEUE_LINES);
    if (next == log_tail) {
        log_tail = (uint8_t)((log_tail + 1u) % LOG_QUEUE_LINES);
    }

    strncpy(log_queue[log_head], line, LOG_LINE_MAX - 1u);
    log_queue[log_head][LOG_LINE_MAX - 1u] = '\0';
    log_head = next;
}

void log_init(void) {
    log_head = 0;
    log_tail = 0;
}

void log_printf(const char *fmt, ...) {
    char buf[LOG_LINE_MAX];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    log_enqueue(buf);
}

void log_stage(const char *stage) {
    log_printf("INIT %s", stage);
}

void log_flush(void) {
    if (!tud_inited() || !tud_cdc_connected()) {
        return;
    }

    while (log_tail != log_head) {
        tud_cdc_write_str(log_queue[log_tail]);
        tud_cdc_write_str("\r\n");
        log_tail = (uint8_t)((log_tail + 1u) % LOG_QUEUE_LINES);
    }

    tud_cdc_write_flush();
}
