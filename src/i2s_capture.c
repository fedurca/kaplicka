#include "i2s_capture.h"
#include "board_config.h"
#include "hardware/dma.h"
#include "hardware/pio.h"
#include "i2s_rx.pio.h"
#include <string.h>

#define SAMPLES_PER_MS (AUDIO_SAMPLE_RATE / 1000)
#define CAPTURE_BUFFER_SAMPLES (SAMPLES_PER_MS * 2)

#if KAPLICKA_ENABLE_I2S

static int32_t capture_buf[CAPTURE_BUFFER_SAMPLES];
static int dma_chan;
static PIO pio_inst;
static uint sm_idx;

void i2s_capture_init(void) {
    pio_inst = pio0;
    sm_idx = 0;
    uint offset = pio_add_program(pio_inst, &i2s_rx_program);
    i2s_rx_program_init(pio_inst, sm_idx, offset, PIN_I2S_DATA, PIN_I2S_WS, PIN_I2S_SCLK, AUDIO_SAMPLE_RATE);

    dma_chan = dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config(dma_chan);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, false);
    channel_config_set_write_increment(&c, true);
    channel_config_set_dreq(&c, pio_get_dreq(pio_inst, sm_idx, false));
    dma_channel_configure(dma_chan, &c, capture_buf, &pio_inst->rxf[sm_idx],
                          CAPTURE_BUFFER_SAMPLES, true);

    pio_sm_set_enabled(pio_inst, sm_idx, true);
}

int16_t i2s_capture_sample(void) {
    static uint32_t idx;
    int32_t raw = capture_buf[idx % CAPTURE_BUFFER_SAMPLES];
    idx = (idx + 1) % CAPTURE_BUFFER_SAMPLES;
    return (int16_t)(raw >> 16);
}

#else

void i2s_capture_init(void) {
}

int16_t i2s_capture_sample(void) {
    return 0;
}

#endif

void i2s_capture_fill_usb(int16_t *out, size_t count) {
    for (size_t i = 0; i < count; i++) {
        out[i] = i2s_capture_sample();
    }
}

size_t i2s_capture_samples_per_packet(void) {
    return SAMPLES_PER_MS;
}
