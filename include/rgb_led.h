#ifndef KAPLICKA_RGB_LED_H
#define KAPLICKA_RGB_LED_H

#include <stdbool.h>

bool rgb_led_init(void);
bool rgb_led_ready(void);
void rgb_led_tick(void);

#endif
