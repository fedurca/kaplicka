#include "protocol.h"
#include "config_store.h"
#include "debug.h"
#include "log.h"
#include "pattern_player.h"
#include "patterns.h"
#include "relay.h"
#include "kaplicka.h"
#include "build_info.h"
#include "tusb.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include "pico/time.h"

static char line_buf[128];
static size_t line_len;

static void protocol_write(const char *msg) {
    if (tud_cdc_connected()) {
        tud_cdc_write_str(msg);
        tud_cdc_write_flush();
        return;
    }
    log_printf("REPLY %s", msg);
}

void protocol_emit(const char *fmt, ...) {
    char buf[160];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    protocol_write(buf);
    if (tud_cdc_connected()) {
        tud_cdc_write_str("\r\n");
        tud_cdc_write_flush();
    }
}

void protocol_emit_sequence_start(pattern_id_t pattern, uint32_t seq_id, uint32_t duration_ms) {
    protocol_emit("EVENT SEQUENCE_START %lld %u %s %u",
                  (long long)config_now_unix(), seq_id, pattern_name(pattern), duration_ms);
}

void protocol_emit_strike(uint32_t seq_id, uint8_t strike_n) {
    protocol_emit("EVENT STRIKE %lld %u %u",
                  (long long)config_now_unix(), seq_id, strike_n);
}

void protocol_emit_sequence_done(uint32_t seq_id) {
    protocol_emit("EVENT SEQUENCE_DONE %lld %u", (long long)config_now_unix(), seq_id);
}

static void handle_line(char *line) {
    kaplicka_config_t *cfg = config_get();

    if (strncmp(line, "TIME ", 5) == 0) {
        config_sync_time(strtoll(line + 5, NULL, 10));
        protocol_emit("OK TIME");
    } else if (strncmp(line, "PULSE ", 6) == 0) {
        cfg->pulse_ms = (uint32_t)atoi(line + 6);
        protocol_emit("OK PULSE %u", cfg->pulse_ms);
    } else if (strncmp(line, "WINDUP ", 7) == 0) {
        cfg->wind_up_count = (uint32_t)atoi(line + 7);
        protocol_emit("OK WINDUP %u", cfg->wind_up_count);
    } else if (strncmp(line, "INTERVAL ", 9) == 0) {
        cfg->strike_interval_ms = (uint32_t)atoi(line + 9);
        protocol_emit("OK INTERVAL %u", cfg->strike_interval_ms);
    } else if (strncmp(line, "RECORD ", 7) == 0) {
        cfg->record_duration_ms = (uint32_t)atoi(line + 7);
        protocol_emit("OK RECORD %u", cfg->record_duration_ms);
    } else if (strncmp(line, "ADD ", 4) == 0) {
        int h, m, s;
        char pname[16];
        if (sscanf(line + 4, "%d:%d:%d %15s", &h, &m, &s, pname) >= 3) {
            if (cfg->schedule_count < KAPLICKA_MAX_SCHEDULE) {
                schedule_entry_t *e = &cfg->schedule[cfg->schedule_count++];
                e->h = (uint8_t)h;
                e->m = (uint8_t)m;
                e->s = (uint8_t)s;
                pattern_id_t pid = PATTERN_POLEDNE;
                if (pname[0] && !pattern_id_from_name(pname, &pid)) {
                    cfg->schedule_count--;
                    protocol_emit("ERR UNKNOWN_PATTERN");
                    return;
                }
                e->pattern_id = (uint8_t)pid;
                protocol_emit("OK ADD");
            } else {
                protocol_emit("ERR SCHEDULE_FULL");
            }
        } else {
            protocol_emit("ERR BAD_ADD");
        }
    } else if (strcmp(line, "CLEAR") == 0) {
        cfg->schedule_count = 0;
        protocol_emit("OK CLEAR");
    } else if (strcmp(line, "SAVE") == 0) {
        protocol_emit(config_save() ? "OK SAVE" : "ERR SAVE");
    } else if (strcmp(line, "LOAD") == 0) {
        protocol_emit(config_load() ? "OK LOAD" : "ERR LOAD");
    } else if (strcmp(line, "PING") == 0) {
        protocol_emit("PONG uptime=%llu",
                      (unsigned long long)(time_us_64() / 1000000ULL));
    } else if (strcmp(line, "RELAY") == 0 || strcmp(line, "CLICK") == 0) {
        relay_pulse(cfg->pulse_ms);
        protocol_emit("OK RELAY pin=%u ms=%u", relay_pin(), cfg->pulse_ms);
    } else if (strcmp(line, "DEBUG") == 0) {
        debug_dump();
    } else if (strcmp(line, "DEBUG ON") == 0) {
        debug_set_periodic(true);
        protocol_emit("OK DEBUG ON");
    } else if (strcmp(line, "DEBUG OFF") == 0) {
        debug_set_periodic(false);
        protocol_emit("OK DEBUG OFF");
    } else if (strcmp(line, "STATUS") == 0) {
        protocol_emit("STATUS version=%s build=%s build_id=%s time=%lld windup=%u interval=%u pulse=%u schedule=%u",
                        KAPLICKA_VERSION_STRING, KAPLICKA_BUILD_DATE, KAPLICKA_BUILD_ID,
                        (long long)config_now_unix(), cfg->wind_up_count,
                        cfg->strike_interval_ms, cfg->pulse_ms, cfg->schedule_count);
        for (uint8_t i = 0; i < cfg->schedule_count; i++) {
            schedule_entry_t *e = &cfg->schedule[i];
            protocol_emit("  %02u:%02u:%02u %s", e->h, e->m, e->s,
                            pattern_name((pattern_id_t)e->pattern_id));
        }
    } else if (strncmp(line, "PLAY ", 5) == 0) {
        pattern_id_t pid;
        if (pattern_id_from_name(line + 5, &pid)) {
            if (pattern_player_start(pid)) {
                protocol_emit("OK PLAY %s", pattern_name(pid));
            } else {
                protocol_emit("ERR BUSY");
            }
        } else {
            protocol_emit("ERR UNKNOWN_PATTERN");
        }
    } else if (line[0] != '\0') {
        protocol_emit("ERR UNKNOWN_CMD");
    }
}

void protocol_poll(void) {
    while (tud_cdc_available()) {
        char c = (char)tud_cdc_read_char();
        if (c == '\r') continue;
        if (c == '\n') {
            line_buf[line_len] = '\0';
            handle_line(line_buf);
            line_len = 0;
        } else if (line_len + 1 < sizeof(line_buf)) {
            line_buf[line_len++] = c;
        }
    }
}
