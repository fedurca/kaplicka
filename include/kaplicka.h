#ifndef KAPLICKA_H
#define KAPLICKA_H

#include <stdint.h>
#include <stdbool.h>

#define KAPLICKA_MAGIC 0x4B41504Cu  // 'KAPL'
#define KAPLICKA_CONFIG_VERSION 1
#define KAPLICKA_MAX_SCHEDULE 16

typedef enum {
    PATTERN_POLEDNE = 0,
    PATTERN_KLEKANI,
    PATTERN_UMR_MUZ,
    PATTERN_UMR_ZENA,
    PATTERN_TEST,
    PATTERN_COUNT
} pattern_id_t;

typedef struct {
    uint8_t h;
    uint8_t m;
    uint8_t s;
    uint8_t pattern_id;
} schedule_entry_t;

typedef struct {
    uint32_t magic;
    uint16_t version;
    int32_t utc_offset_sec;
    int64_t time_base_unix;
    int64_t time_base_boot_us;
    uint32_t pulse_ms;
    uint32_t wind_up_count;
    uint32_t wind_up_interval_ms;
    uint32_t strike_interval_ms;
    uint32_t record_duration_ms;
    uint8_t schedule_count;
    schedule_entry_t schedule[KAPLICKA_MAX_SCHEDULE];
    uint32_t crc32;
} kaplicka_config_t;

const char *pattern_name(pattern_id_t id);
uint32_t pattern_duration_ms(pattern_id_t id, const kaplicka_config_t *cfg);
bool pattern_id_from_name(const char *name, pattern_id_t *out);

#endif
