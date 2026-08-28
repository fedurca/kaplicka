#ifndef KAPLICKA_BOARD_CONFIG_H
#define KAPLICKA_BOARD_CONFIG_H

// Waveshare RP2350-Relay-6CH / -W (DEV_Config.h, RP2350B)
#define RELAY1_PIN 26
#define RELAY2_PIN 27
#define RELAY3_PIN 28
#define RELAY4_PIN 29
#define RELAY5_PIN 30
#define RELAY6_PIN 31
#define RELAY_BELL_PIN RELAY1_PIN
#define RELAY_ACTIVE_HIGH 1

// Onboard WS2812 — Waveshare „Onboard RGB LED Test Demo“: GPIO36 + pio_set_gpio_base(16), WRGB
#define PIN_RGB_LED 36
#define PIN_RGB_LED_PIO_BASE 16
#define RGB_LED_BRIGHTNESS 128
#define RGB_LED_CYCLE_MS 500
#define RGB_LED_BUSY_CYCLE_MS 150

// I2S mikrofon ICS-43434 — zapni až po zapojení (viz wiring_and_bom.md)
#ifndef KAPLICKA_ENABLE_I2S
#define KAPLICKA_ENABLE_I2S 0
#endif

#define PIN_I2S_WS   4
#define PIN_I2S_SCLK 1
#define PIN_I2S_DATA 2

#define AUDIO_SAMPLE_RATE 16000

#endif
