#ifndef KAPLICKA_PROTOCOL_H
#define KAPLICKA_PROTOCOL_H

#include "kaplicka.h"
#include <stdarg.h>

void protocol_poll(void);
void protocol_emit(const char *fmt, ...);
void protocol_emit_sequence_start(pattern_id_t pattern, uint32_t seq_id, uint32_t duration_ms);
void protocol_emit_strike(uint32_t seq_id, uint8_t strike_n);
void protocol_emit_sequence_done(uint32_t seq_id);

#endif
