#ifndef KAPLICKA_PATTERN_PLAYER_H
#define KAPLICKA_PATTERN_PLAYER_H

#include "kaplicka.h"
#include <stdbool.h>

bool pattern_player_busy(void);
bool pattern_player_start(pattern_id_t pattern);
void pattern_player_tick(void);

#endif
