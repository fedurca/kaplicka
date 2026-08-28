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
static uint8_t color_phase;

static void put_rgb(uint8_t r, uint8_t g, uint8_t b) {
    if (!rgb_ready) {
        return;
    }

    r = (uint8_t)((uint16_t)r * RGB_LED_BRIGHTNESS / 255u);
    g = (uint8_t)((uint16_t)g * RGB_LED_BRIGHTNESS / 255u);
    b = (uint8_t)((uint16_t)b * RGB_LED_BRIGHTNESS / 255u);

    uint32_t pixel = ((uint32_t)g << 16) | ((uint32_t)r << 8) | (uint32_t)b;
    pio_sm_put_blocking(rgb_pio, rgb_sm, pixel << 8u);
}

static void show_phase(uint8_t phase) {
    switch (phase % 3u) {
    case 0:
        put_rgb(255, 0, 0);
        break;
    case 1:
        put_rgb(0, 255, 0);
        break;
    default:
        put_rgb(0, 0, 255);
        break;
    }
}

bool rgb_led_ready(void) {
    return rgb_ready;
}

bool rgb_led_init(void) {
    rgb_ready = false;
    color_phase = 0;

#if KAPLICKA_ENABLE_I2S
    rgb_pio = pio1;
#else
    rgb_pio = pio0;
#endif
    rgb_sm = 0;

    if (pio_set_gpio_base(rgb_pio, PIN_RGB_LED_PIO_BASE) != 0) {
        return false;
    }

    if (!pio_can_add_program(rgb_pio, &ws2812_program)) {
        return false;
    }
    rgb_offset = pio_add_program(rgb_pio, &ws2812_program);

    ws2812_program_init(rgb_pio, rgb_sm, rgb_offset, PIN_RGB_LED, 800000, true);
    rgb_ready = true;

    show_phase(0);
    show_phase(1);
    show_phase(2);
    color_phase = 0;
    show_phase(color_phase);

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

    uint32_t interval_ms = RGB_LED_CYCLE_MS;
    if (pattern_player_busy()) {
        interval_ms = RGB_LED_BUSY_CYCLE_MS;
    }

    color_phase = (uint8_t)((color_phase + 1u) % 3u);
    show_phase(color_phase);
    next_update = delayed_by_ms(get_absolute_time(), interval_ms);
}
