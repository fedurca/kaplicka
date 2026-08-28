#include "relay.h"
#include "board_config.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"

static uint relay_pin;

void relay_init(void) {
    relay_pin = RELAY_BELL_PIN;
    gpio_init(relay_pin);
    gpio_set_dir(relay_pin, GPIO_OUT);
    gpio_put(relay_pin, 0);
}

void relay_pulse(uint32_t duration_ms) {
    gpio_put(relay_pin, 1);
    sleep_ms(duration_ms);
    gpio_put(relay_pin, 0);
}
