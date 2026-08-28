#include "rgb_led.h"
#include "board_config.h"
#include "pattern_player.h"
#include "hardware/pio.h"
#include "pico/time.h"
#include "ws2812.pio.h"

static PIO rgb_pio;
static uint rgb_sm;
static uint rgb_offset;
static bool rgb_ready;
static absolute_time_t next_update;

static void put_pixel(uint8_t r, uint8_t g, uint8_t b) {
    if (!rgb_ready) {
        return;
    }

    r = (uint8_t)((uint16_t)r * RGB_LED_BRIGHTNESS / 255u);
    g = (uint8_t)((uint16_t)g * RGB_LED_BRIGHTNESS / 255u);
    b = (uint8_t)((uint16_t)b * RGB_LED_BRIGHTNESS / 255u);

    uint32_t grb = ((uint32_t)g << 16) | ((uint32_t)r << 8) | (uint32_t)b;
    pio_sm_put_blocking(rgb_pio, rgb_sm, grb << 8u);
}

static void wheel_color(uint16_t step, uint8_t *r, uint8_t *g, uint8_t *b) {
    step %= 768;
    uint8_t sector = (uint8_t)(step / 128u);
    uint8_t offset = (uint8_t)((step % 128u) * 2u);

    switch (sector) {
    case 0:
        *r = 255;
        *g = offset;
        *b = 0;
        break;
    case 1:
        *r = (uint8_t)(255u - offset);
        *g = 255;
        *b = 0;
        break;
    case 2:
        *r = 0;
        *g = 255;
        *b = offset;
        break;
    case 3:
        *r = 0;
        *g = (uint8_t)(255u - offset);
        *b = 255;
        break;
    case 4:
        *r = offset;
        *g = 0;
        *b = 255;
        break;
    default:
        *r = 255;
        *g = 0;
        *b = (uint8_t)(255u - offset);
        break;
    }
}

static void boot_self_test(void) {
    put_pixel(64, 0, 0);
    sleep_ms(150);
    put_pixel(0, 64, 0);
    sleep_ms(150);
    put_pixel(0, 0, 64);
    sleep_ms(150);
}

bool rgb_led_ready(void) {
    return rgb_ready;
}

bool rgb_led_init(void) {
    rgb_ready = false;
    rgb_pio = pio1;

    if (pio_set_gpio_base(rgb_pio, PIN_RGB_LED_PIO_BASE) != 0) {
        return false;
    }

    if (!pio_claim_free_sm_and_add_program_for_gpio_range(&ws2812_program, &rgb_pio, &rgb_sm,
                                                          &rgb_offset, PIN_RGB_LED, 1, false)) {
        return false;
    }

    ws2812_program_init(rgb_pio, rgb_sm, rgb_offset, PIN_RGB_LED, 800000, true);
    rgb_ready = true;
    boot_self_test();
    next_update = delayed_by_ms(get_absolute_time(), RGB_LED_CYCLE_MS);
    return true;
}

void rgb_led_tick(void) {
    if (!rgb_ready) {
        return;
    }

    if (absolute_time_diff_us(get_absolute_time(), next_update) > 0) {
        return;
    }

    static uint16_t hue;
    uint32_t interval_ms = RGB_LED_CYCLE_MS;
    uint16_t step = 1;

    if (pattern_player_busy()) {
        interval_ms = RGB_LED_BUSY_CYCLE_MS;
        step = 4;
    }

    uint8_t r, g, b;
    wheel_color(hue, &r, &g, &b);
    put_pixel(r, g, b);
    hue = (uint16_t)((hue + step) % 768u);
    next_update = delayed_by_ms(get_absolute_time(), interval_ms);
}
