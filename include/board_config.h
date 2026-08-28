#ifndef KAPLICKA_BOARD_CONFIG_H
#define KAPLICKA_BOARD_CONFIG_H

// Waveshare RP2350-Relay-6CH-W – ověřit proti oficiálnímu DEV_Config.h
#define RELAY_BELL_PIN 16

// Onboard WS2812 (RGB_CTRL = GPIO0 dle Waveshare schématu)
#define PIN_RGB_LED 0
#define RGB_LED_BRIGHTNESS 64
#define RGB_LED_CYCLE_MS 50
#define RGB_LED_BUSY_CYCLE_MS 20

// I2S mikrofon ICS-43434 (mono, SEL -> GND)
// WS (LRCL) na GP4 – GP0 je rezervovaný pro onboard RGB LED
#define PIN_I2S_WS   4
#define PIN_I2S_SCLK 1
#define PIN_I2S_DATA 2

#define AUDIO_SAMPLE_RATE 16000

#endif
