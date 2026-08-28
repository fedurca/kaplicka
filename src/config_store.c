#include "config_store.h"
#include "hardware/flash.h"
#include "pico/bootrom.h"
#include "pico/time.h"
#include <string.h>

static kaplicka_config_t runtime_config;

static uint32_t crc32(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (~(crc & 1u) + 1u));
        }
    }
    return ~crc;
}

static const uint8_t *flash_config_ptr(void) {
    return (const uint8_t *)(XIP_BASE + PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE);
}

void config_set_defaults(kaplicka_config_t *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->magic = KAPLICKA_MAGIC;
    cfg->version = KAPLICKA_CONFIG_VERSION;
    cfg->pulse_ms = 200;
    cfg->wind_up_count = 3;
    cfg->wind_up_interval_ms = 800;
    cfg->strike_interval_ms = 3000;
    cfg->record_duration_ms = 45000;
    cfg->schedule_count = 0;
}

kaplicka_config_t *config_get(void) {
    return &runtime_config;
}

bool config_load(void) {
    const kaplicka_config_t *flash_cfg = (const kaplicka_config_t *)flash_config_ptr();
    kaplicka_config_t tmp;
    memcpy(&tmp, flash_cfg, sizeof(tmp));

    if (tmp.magic != KAPLICKA_MAGIC) {
        config_set_defaults(&runtime_config);
        return false;
    }

    uint32_t stored_crc = tmp.crc32;
    tmp.crc32 = 0;
    uint32_t calc = crc32((const uint8_t *)&tmp, sizeof(tmp));
    if (calc != stored_crc) {
        config_set_defaults(&runtime_config);
        return false;
    }

    tmp.crc32 = stored_crc;
    runtime_config = tmp;
    return true;
}

bool config_save(void) {
    kaplicka_config_t tmp = runtime_config;
    tmp.crc32 = 0;
    tmp.crc32 = crc32((const uint8_t *)&tmp, sizeof(tmp));

    uint8_t buf[FLASH_SECTOR_SIZE];
    memset(buf, 0xFF, sizeof(buf));
    memcpy(buf, &tmp, sizeof(tmp));

    uint32_t offset = PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE;
    uint32_t ints = save_and_disable_interrupts();
    flash_range_erase(offset, FLASH_SECTOR_SIZE);
    flash_range_program(offset, buf, FLASH_SECTOR_SIZE);
    restore_interrupts(ints);

    runtime_config = tmp;
    return true;
}

void config_sync_time(int64_t unix_ts) {
    runtime_config.time_base_unix = unix_ts;
    runtime_config.time_base_boot_us = (int64_t)time_us_64();
}

int64_t config_now_unix(void) {
    if (runtime_config.time_base_boot_us == 0) {
        return 0;
    }
    int64_t elapsed_us = (int64_t)time_us_64() - runtime_config.time_base_boot_us;
    return runtime_config.time_base_unix + elapsed_us / 1000000;
}
