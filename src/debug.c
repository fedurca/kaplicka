#include "debug.h"
#include "build_info.h"
#include "config_store.h"
#include "log.h"
#include "pattern_player.h"
#include "patterns.h"
#include "relay.h"
#include "rgb_led.h"
#include "pico/time.h"
#include "tusb.h"

static bool debug_periodic = true;
static bool boot_banner_sent;
static absolute_time_t next_heartbeat;

void debug_init(void) {
    boot_banner_sent = false;
    next_heartbeat = delayed_by_ms(get_absolute_time(), 3000);

    log_printf("=== Kaplicka %s (%s) ===", KAPLICKA_VERSION_STRING, KAPLICKA_BUILD_DATE);
    log_printf("build_id=%s", KAPLICKA_BUILD_ID);
    log_printf("INFO Open USB serial (CDC), 115200 baud, DTR on (screen/minicom)");
    log_printf("INFO Commands: STATUS | DEBUG | PING | RELAY | PLAY TEST");
}

void debug_dump(void) {
    kaplicka_config_t *cfg = config_get();
    int64_t now = config_now_unix();
    uint64_t uptime_s = time_us_64() / 1000000ULL;
    bool time_synced = cfg->time_base_boot_us != 0;

    log_printf("DEBUG version=%s build=%s build_id=%s uptime=%llu",
               KAPLICKA_VERSION_STRING, KAPLICKA_BUILD_DATE, KAPLICKA_BUILD_ID,
               (unsigned long long)uptime_s);
    log_printf("DEBUG time=%lld synced=%s schedule=%u pulse=%u windup=%u interval=%u",
               (long long)now, time_synced ? "yes" : "no", cfg->schedule_count,
               cfg->pulse_ms, cfg->wind_up_count, cfg->strike_interval_ms);
    log_printf("DEBUG usb=%s cdc=%s rgb=%s relay_pin=%u relay_level=%d player=%s pattern=%s seq=%u strike=%u",
               tud_mounted() ? "up" : "down",
               tud_cdc_connected() ? "up" : "down",
               rgb_led_ready() ? "ok" : "fail",
               relay_pin(),
               relay_level(),
               pattern_player_state_name(),
               pattern_player_busy() ? pattern_name(pattern_player_active_pattern()) : "-",
               pattern_player_seq_id(), pattern_player_strike_num());
}

void debug_set_periodic(bool enabled) {
    debug_periodic = enabled;
    next_heartbeat = delayed_by_ms(get_absolute_time(), 3000);
}

void debug_tick(void) {
    if (!boot_banner_sent && tud_cdc_connected()) {
        log_printf("BOOT CDC connected");
        debug_dump();
        boot_banner_sent = true;
    }

    if (!debug_periodic) {
        return;
    }

    if (absolute_time_diff_us(get_absolute_time(), next_heartbeat) > 0) {
        return;
    }

    log_printf("HEARTBEAT uptime=%llu player=%s rgb=%s relay=%u level=%d cdc=%s",
               (unsigned long long)(time_us_64() / 1000000ULL),
               pattern_player_state_name(),
               rgb_led_ready() ? "ok" : "fail",
               relay_pin(),
               relay_level(),
               tud_cdc_connected() ? "up" : "down");
    next_heartbeat = delayed_by_ms(get_absolute_time(), 5000);
}
