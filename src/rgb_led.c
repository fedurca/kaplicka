#include "rgb_led.h"
#include "board_config.h"
#include "pattern_player.h"
#include "hardware/pio.h"
#include "pico/time.h"
#include "ws2812.pio.h"

static PIO rgb_pio = pio1;
static uint rgb_sm;
static uint rgb_offset;
static absolute_time_t next_update;

static void put_pixel(uint8_t r, uint8_t g, uint8_t b) {
    r = (uint8_t)((uint16_t)r * RGB_LED_BRIGHTNESS / 255u);
    g = (uint8_t)((uint16_t)g * RGB_LED_BRIGHTNESS / 255u);
    b = (uint8_t)((uint16_t)b * RGB_LED_BRIGHTNESS / 255u);
    pio_sm_put_blocking(rgb_pio, rgb_sm,
                        ((uint32_t)g << 24) | ((uint32_t)r << 16) | ((uint32_t)b << 8));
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

void rgb_led_init(void) {
    rgb_offset = pio_add_program(rgb_pio, &ws2812_program);
    ws2812_program_init(rgb_pio, rgb_sm, rgb_offset, PIN_RGB_LED, 800000, false);
    put_pixel(0, 8, 0);
    next_update = delayed_by_ms(get_absolute_time(), RGB_LED_CYCLE_MS);
}

void rgb_led_tick(void) {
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
