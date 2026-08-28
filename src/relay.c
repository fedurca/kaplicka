#include "relay.h"
#include "board_config.h"
#include "log.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"

static uint s_relay_gpio;
static bool s_relay_on;

static void relay_drive(bool on) {
#if RELAY_ACTIVE_HIGH
    gpio_put(s_relay_gpio, on ? 1 : 0);
#else
    gpio_put(s_relay_gpio, on ? 0 : 1);
#endif
    s_relay_on = on;
}

void relay_init(void) {
    s_relay_gpio = RELAY_BELL_PIN;
    gpio_init(s_relay_gpio);
    gpio_set_dir(s_relay_gpio, GPIO_OUT);
    relay_drive(false);
}

void relay_pulse(uint32_t duration_ms) {
    log_printf("RELAY pulse pin=%u ms=%u level=1", s_relay_gpio, duration_ms);
    relay_drive(true);
    sleep_ms(duration_ms);
    relay_drive(false);
    log_printf("RELAY pulse pin=%u done level=0", s_relay_gpio);
}

unsigned int relay_pin(void) {
    return s_relay_gpio;
}

bool relay_is_on(void) {
    return s_relay_on;
}

int relay_level(void) {
    return gpio_get(s_relay_gpio) ? 1 : 0;
}
