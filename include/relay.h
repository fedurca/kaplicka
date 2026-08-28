#ifndef KAPLICKA_RELAY_H
#define KAPLICKA_RELAY_H

#include <stdbool.h>
#include <stdint.h>

void relay_init(void);
void relay_pulse(uint32_t duration_ms);
unsigned int relay_pin(void);
bool relay_is_on(void);
int relay_level(void);

#endif
