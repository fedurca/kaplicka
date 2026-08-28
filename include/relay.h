#ifndef KAPLICKA_RELAY_H
#define KAPLICKA_RELAY_H

#include <stdint.h>

void relay_init(void);
void relay_pulse(uint32_t duration_ms);
unsigned int relay_pin(void);

#endif
