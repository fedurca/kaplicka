#include "audio_usb.h"
#include "board_config.h"
#include "config_store.h"
#include "i2s_capture.h"
#include "pattern_player.h"
#include "protocol.h"
#include "relay.h"
#include "scheduler.h"
#include "pico/stdlib.h"
#include "tusb.h"

int main(void) {
    stdio_uart_init();

    relay_init();
    config_load();
    scheduler_init();
    i2s_capture_init();
    audio_usb_init();

    tusb_init();

    while (true) {
        tud_task();
        protocol_poll();
        scheduler_tick();
        pattern_player_tick();
    }

    return 0;
}
