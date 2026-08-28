#ifndef KAPLICKA_PATTERNS_H
#define KAPLICKA_PATTERNS_H

#include "kaplicka.h"

uint8_t pattern_segment_count(pattern_id_t id);
void pattern_get_segment(pattern_id_t id, uint8_t seg_idx, uint8_t *strikes, uint32_t *interval_ms, uint32_t *pause_after_ms);

#endif
