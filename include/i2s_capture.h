#ifndef KAPLICKA_I2S_CAPTURE_H
#define KAPLICKA_I2S_CAPTURE_H

#include <stddef.h>
#include <stdint.h>

void i2s_capture_init(void);
int16_t i2s_capture_sample(void);
void i2s_capture_fill_usb(int16_t *out, size_t count);
size_t i2s_capture_samples_per_packet(void);

#endif
