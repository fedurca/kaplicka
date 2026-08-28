#ifndef KAPLICKA_DEBUG_H
#define KAPLICKA_DEBUG_H

#include <stdbool.h>

void debug_init(void);
void debug_tick(void);
void debug_dump(void);
void debug_set_periodic(bool enabled);

#endif
