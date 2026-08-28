#include "scheduler.h"
#include "config_store.h"
#include "pattern_player.h"
#include "pico/time.h"
#include <string.h>

static int last_trigger_day = -1;
static uint8_t triggered_mask[KAPLICKA_MAX_SCHEDULE];

static int64_t today_key(void) {
    int64_t now = config_now_unix();
    if (now <= 0) return -1;
    return now / 86400;
}

static bool already_triggered(uint8_t idx) {
    int64_t day = today_key();
    if (day < 0) return true;
    if ((int)day != last_trigger_day) {
        memset(triggered_mask, 0, sizeof(triggered_mask));
        last_trigger_day = (int)day;
    }
    return triggered_mask[idx];
}

static void mark_triggered(uint8_t idx) {
    triggered_mask[idx] = 1;
}

void scheduler_init(void) {
    last_trigger_day = -1;
    memset(triggered_mask, 0, sizeof(triggered_mask));
}

void scheduler_tick(void) {
    if (pattern_player_busy()) return;

    kaplicka_config_t *cfg = config_get();
    int64_t now = config_now_unix();
    if (now <= 0) return;

    int64_t day_sec = now % 86400;
    int h = (int)(day_sec / 3600);
    int m = (int)((day_sec % 3600) / 60);
    int s = (int)(day_sec % 60);

    for (uint8_t i = 0; i < cfg->schedule_count; i++) {
        schedule_entry_t *e = &cfg->schedule[i];
        if (e->h == h && e->m == m && e->s == s && !already_triggered(i)) {
            mark_triggered(i);
            pattern_player_start((pattern_id_t)e->pattern_id);
            return;
        }
    }
}
