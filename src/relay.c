#include "relay.h"
#include "board_config.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"

static uint s_relay_gpio;

void relay_init(void) {
    s_relay_gpio = RELAY_BELL_PIN;
    gpio_init(s_relay_gpio);
    gpio_set_dir(s_relay_gpio, GPIO_OUT);
    gpio_put(s_relay_gpio, 0);
}

void relay_pulse(uint32_t duration_ms) {
    gpio_put(s_relay_gpio, 1);
    sleep_ms(duration_ms);
    gpio_put(s_relay_gpio, 0);
}

unsigned int relay_pin(void) {
    return s_relay_gpio;
}
