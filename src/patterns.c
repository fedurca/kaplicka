#include "kaplicka.h"
#include <string.h>

typedef struct {
    uint8_t strikes;
    uint32_t interval_ms;
    uint32_t pause_after_ms;
} pattern_segment_t;

static const pattern_segment_t pattern_segments[PATTERN_COUNT][4] = {
    [PATTERN_POLEDNE]  = { {12, 0, 0}, {0, 0, 0} },
    [PATTERN_KLEKANI]  = { {6, 0, 0}, {0, 0, 0} },
    [PATTERN_UMR_MUZ]  = { {3, 0, 5000}, {3, 0, 10000}, {3, 0, 0}, {0, 0, 0} },
    [PATTERN_UMR_ZENA] = { {3, 0, 5000}, {3, 0, 0}, {0, 0, 0} },
    [PATTERN_TEST]     = { {4, 1000, 0}, {0, 0, 0} },
};

static const char *const pattern_names[PATTERN_COUNT] = {
    "POLEDNE", "KLEKANI", "UMR_MUZ", "UMR_ZENA", "TEST"
};

const char *pattern_name(pattern_id_t id) {
    if (id >= PATTERN_COUNT) return "UNKNOWN";
    return pattern_names[id];
}

bool pattern_id_from_name(const char *name, pattern_id_t *out) {
    for (int i = 0; i < PATTERN_COUNT; i++) {
        if (strcmp(name, pattern_names[i]) == 0) {
            *out = (pattern_id_t)i;
            return true;
        }
    }
    return false;
}

uint32_t pattern_duration_ms(pattern_id_t id, const kaplicka_config_t *cfg) {
    if (id >= PATTERN_COUNT || !cfg) return 0;

    uint32_t strike_iv = cfg->strike_interval_ms;
    uint32_t wind_ms = cfg->wind_up_count * cfg->wind_up_interval_ms;
    uint32_t total = wind_ms + 2000;

    for (int s = 0; s < 4; s++) {
        const pattern_segment_t *seg = &pattern_segments[id][s];
        if (seg->strikes == 0) break;
        uint32_t iv = seg->interval_ms ? seg->interval_ms : strike_iv;
        if (seg->strikes > 1) {
            total += (seg->strikes - 1) * iv;
        }
        total += seg->pause_after_ms;
    }
    return total;
}

uint8_t pattern_segment_count(pattern_id_t id) {
    uint8_t n = 0;
    for (int s = 0; s < 4; s++) {
        if (pattern_segments[id][s].strikes == 0) break;
        n++;
    }
    return n;
}

void pattern_get_segment(pattern_id_t id, uint8_t seg_idx, uint8_t *strikes, uint32_t *interval_ms, uint32_t *pause_after_ms) {
    const pattern_segment_t *seg = &pattern_segments[id][seg_idx];
    *strikes = seg->strikes;
    *interval_ms = seg->interval_ms;
    *pause_after_ms = seg->pause_after_ms;
}
