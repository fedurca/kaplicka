#include "debug.h"
#include "build_info.h"
#include "config_store.h"
#include "pattern_player.h"
#include "patterns.h"
#include "protocol.h"
#include "pico/stdlib.h"
#include "pico/time.h"
#include "tusb.h"
#include <stdarg.h>
#include <stdio.h>

static bool debug_periodic;
static bool cdc_banner_sent;
static absolute_time_t next_heartbeat;

static void debug_log(const char *fmt, ...) {
    char buf[192];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    printf("%s\n", buf);
    if (tud_cdc_connected()) {
        protocol_emit("%s", buf);
    }
}

static void debug_on_connect(void) {
    if (cdc_banner_sent || !tud_cdc_connected()) {
        return;
    }

    debug_log("BOOT version=%s build=%s build_id=%s",
              KAPLICKA_VERSION_STRING, KAPLICKA_BUILD_DATE, KAPLICKA_BUILD_ID);
    cdc_banner_sent = true;
}

void debug_init(void) {
    debug_periodic = false;
    cdc_banner_sent = false;
    next_heartbeat = delayed_by_ms(get_absolute_time(), 10000);

    printf("\n=== Kaplicka %s (%s) ===\n",
           KAPLICKA_VERSION_STRING, KAPLICKA_BUILD_DATE);
    printf("build_id=%s  UART debug ready\n", KAPLICKA_BUILD_ID);
}

void debug_dump(void) {
    kaplicka_config_t *cfg = config_get();
    int64_t now = config_now_unix();
    uint64_t uptime_s = time_us_64() / 1000000ULL;
    bool time_synced = cfg->time_base_boot_us != 0;

    debug_log("DEBUG version=%s build=%s build_id=%s uptime=%llu",
              KAPLICKA_VERSION_STRING, KAPLICKA_BUILD_DATE, KAPLICKA_BUILD_ID,
              (unsigned long long)uptime_s);
    debug_log("DEBUG time=%lld synced=%s schedule=%u pulse=%u windup=%u interval=%u",
              (long long)now, time_synced ? "yes" : "no", cfg->schedule_count,
              cfg->pulse_ms, cfg->wind_up_count, cfg->strike_interval_ms);
    debug_log("DEBUG usb=%s cdc=%s player=%s pattern=%s seq=%u strike=%u",
              tud_mounted() ? "up" : "down",
              tud_cdc_connected() ? "up" : "down",
              pattern_player_state_name(),
              pattern_player_busy() ? pattern_name(pattern_player_active_pattern()) : "-",
              pattern_player_seq_id(), pattern_player_strike_num());
}

void debug_set_periodic(bool enabled) {
    debug_periodic = enabled;
    next_heartbeat = delayed_by_ms(get_absolute_time(), 10000);
}

void debug_tick(void) {
    debug_on_connect();

    if (!debug_periodic) {
        return;
    }

    if (absolute_time_diff_us(get_absolute_time(), next_heartbeat) > 0) {
        return;
    }

    debug_dump();
    next_heartbeat = delayed_by_ms(get_absolute_time(), 10000);
}
