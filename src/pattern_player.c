#include "pattern_player.h"
#include "config_store.h"
#include "patterns.h"
#include "protocol.h"
#include "relay.h"
#include "pico/time.h"

typedef enum {
    PP_IDLE,
    PP_WINDUP,
    PP_STRIKE,
    PP_WAIT
} pp_state_t;

typedef enum {
    WAIT_WINDUP,
    WAIT_INTERVAL,
    WAIT_PAUSE
} wait_reason_t;

static pp_state_t state = PP_IDLE;
static wait_reason_t wait_reason;
static pattern_id_t active_pattern;
static uint32_t seq_id;
static uint8_t seg_idx;
static uint8_t strike_idx;
static uint8_t seg_strikes;
static uint32_t seg_interval_ms;
static uint8_t total_strike_num;
static absolute_time_t wait_until;

static uint32_t next_seq_id(void) {
    static uint32_t counter = 1;
    return counter++;
}

static void finish_sequence(void) {
    protocol_emit_sequence_done(seq_id);
    state = PP_IDLE;
}

static void load_segment(void) {
    uint32_t pause_ms;
    pattern_get_segment(active_pattern, seg_idx, &seg_strikes, &seg_interval_ms, &pause_ms);
    if (seg_interval_ms == 0) {
        seg_interval_ms = config_get()->strike_interval_ms;
    }
    strike_idx = 0;
    (void)pause_ms;
}

static const char *state_name(pp_state_t s) {
    switch (s) {
    case PP_IDLE: return "idle";
    case PP_WINDUP: return "windup";
    case PP_STRIKE: return "strike";
    case PP_WAIT: return "wait";
    default: return "unknown";
    }
}

bool pattern_player_busy(void) {
    return state != PP_IDLE;
}

const char *pattern_player_state_name(void) {
    return state_name(state);
}

pattern_id_t pattern_player_active_pattern(void) {
    return state == PP_IDLE ? PATTERN_COUNT : active_pattern;
}

uint32_t pattern_player_seq_id(void) {
    return seq_id;
}

uint8_t pattern_player_strike_num(void) {
    return total_strike_num;
}

bool pattern_player_start(pattern_id_t pattern) {
    if (state != PP_IDLE || pattern >= PATTERN_COUNT) {
        return false;
    }

    active_pattern = pattern;
    seq_id = next_seq_id();
    seg_idx = 0;
    total_strike_num = 0;

    kaplicka_config_t *cfg = config_get();
    uint32_t dur = pattern_duration_ms(pattern, cfg);
    if (cfg->record_duration_ms > dur) {
        dur = cfg->record_duration_ms;
    }
    protocol_emit_sequence_start(pattern, seq_id, dur);

    if (cfg->wind_up_count > 0) {
        strike_idx = 0;
        state = PP_WINDUP;
    } else {
        load_segment();
        state = PP_STRIKE;
    }
    return true;
}

static void schedule_wait(uint32_t ms, wait_reason_t reason) {
    wait_reason = reason;
    wait_until = delayed_by_ms(get_absolute_time(), ms);
    state = PP_WAIT;
}

static void execute_pulse(bool is_strike) {
    relay_pulse(config_get()->pulse_ms);
    if (is_strike) {
        total_strike_num++;
        protocol_emit_strike(seq_id, total_strike_num);
    }
}

static void after_strike(void) {
    strike_idx++;
    if (strike_idx < seg_strikes) {
        schedule_wait(seg_interval_ms, WAIT_INTERVAL);
        return;
    }

    uint32_t interval_ms, pause_ms;
    pattern_get_segment(active_pattern, seg_idx, &seg_strikes, &interval_ms, &pause_ms);
    if (pause_ms > 0) {
        schedule_wait(pause_ms, WAIT_PAUSE);
        return;
    }

    seg_idx++;
    if (seg_idx >= pattern_segment_count(active_pattern)) {
        finish_sequence();
    } else {
        load_segment();
        state = PP_STRIKE;
    }
}

void pattern_player_tick(void) {
    if (state == PP_IDLE) return;

    kaplicka_config_t *cfg = config_get();

    if (state == PP_WAIT) {
        if (absolute_time_diff_us(get_absolute_time(), wait_until) > 0) {
            return;
        }
        switch (wait_reason) {
        case WAIT_WINDUP:
            state = PP_WINDUP;
            break;
        case WAIT_INTERVAL:
            state = PP_STRIKE;
            break;
        case WAIT_PAUSE:
            seg_idx++;
            if (seg_idx >= pattern_segment_count(active_pattern)) {
                finish_sequence();
            } else {
                load_segment();
                state = PP_STRIKE;
            }
            break;
        }
    }

    if (state == PP_WINDUP) {
        execute_pulse(false);
        strike_idx++;
        if (strike_idx < cfg->wind_up_count) {
            schedule_wait(cfg->wind_up_interval_ms, WAIT_WINDUP);
        } else {
            seg_idx = 0;
            load_segment();
            state = PP_STRIKE;
        }
        return;
    }

    if (state == PP_STRIKE) {
        execute_pulse(true);
        after_strike();
    }
}
