#ifndef KAPLICKA_PATTERN_PLAYER_H
#define KAPLICKA_PATTERN_PLAYER_H

#include "kaplicka.h"
#include <stdbool.h>

bool pattern_player_busy(void);
bool pattern_player_start(pattern_id_t pattern);
void pattern_player_tick(void);

const char *pattern_player_state_name(void);
pattern_id_t pattern_player_active_pattern(void);
uint32_t pattern_player_seq_id(void);
uint8_t pattern_player_strike_num(void);

#endif
