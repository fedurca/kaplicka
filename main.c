#include "audio_usb.h"
#include "board_config.h"
#include "config_store.h"
#include "debug.h"
#include "i2s_capture.h"
#include "log.h"
#include "pattern_player.h"
#include "protocol.h"
#include "relay.h"
#include "rgb_led.h"
#include "scheduler.h"
#include "pico/stdlib.h"
#include "tusb.h"

int main(void) {
    log_init();

    relay_init();
    log_printf("INIT relay OK pin=%u (REL1) level=%d", RELAY_BELL_PIN, relay_level());

    if (!rgb_led_init()) {
        log_printf("INIT rgb FAIL pin=%u", PIN_RGB_LED);
    } else {
        log_printf("INIT rgb OK pin=%u pio_base=%u (Waveshare WS2812 demo)", PIN_RGB_LED,
                   PIN_RGB_LED_PIO_BASE);
    }

    config_load();
    log_stage("config");

    scheduler_init();
    log_stage("scheduler");

    tusb_init();
    log_stage("usb");

    debug_init();

#if KAPLICKA_ENABLE_I2S
    i2s_capture_init();
    log_stage("i2s");
#else
    log_printf("INIT i2s skipped (no mic wired, KAPLICKA_ENABLE_I2S=0)");
#endif

    audio_usb_init();
    log_stage("audio");

    log_stage("ready");

    while (true) {
        tud_task();
        log_flush();
        protocol_poll();
        debug_tick();
        rgb_led_tick();
        scheduler_tick();
        pattern_player_tick();
    }

    return 0;
}
