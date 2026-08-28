#include "audio_usb.h"
#include "board_config.h"
#include "i2s_capture.h"
#include "tusb.h"

static int16_t usb_audio_buf[CFG_TUD_AUDIO_EP_SZ_IN / 2];
static bool mute[2];
static uint16_t volume[2] = {0, 0};
static uint32_t samp_freq = AUDIO_SAMPLE_RATE;
static uint8_t clk_valid = 1;

static audio_control_range_4_n_t(1) sample_freq_rng;

void audio_usb_init(void) {
    samp_freq = AUDIO_SAMPLE_RATE;
    sample_freq_rng.wNumSubRanges = 1;
    sample_freq_rng.subrange[0].bMin = AUDIO_SAMPLE_RATE;
    sample_freq_rng.subrange[0].bMax = AUDIO_SAMPLE_RATE;
    sample_freq_rng.subrange[0].bRes = 0;
}

bool tud_audio_tx_done_pre_load_cb(uint8_t rhport, uint8_t itf, uint8_t ep_in, uint8_t cur_alt_setting) {
    (void)rhport;
    (void)itf;
    (void)ep_in;
    (void)cur_alt_setting;

    size_t n = i2s_capture_samples_per_packet();
    i2s_capture_fill_usb(usb_audio_buf, n);
    tud_audio_write((uint8_t *)usb_audio_buf, n * sizeof(int16_t));
    return true;
}

bool tud_audio_set_req_entity_cb(uint8_t rhport, tusb_control_request_t const *p_request, uint8_t *pBuff) {
    (void)rhport;
    uint8_t channelNum = TU_U16_LOW(p_request->wValue);
    uint8_t ctrlSel = TU_U16_HIGH(p_request->wValue);
    uint8_t entityID = TU_U16_HIGH(p_request->wIndex);

    TU_VERIFY(p_request->bRequest == AUDIO_CS_REQ_CUR);

    if (entityID == 2) {
        switch (ctrlSel) {
        case AUDIO_FU_CTRL_MUTE:
            TU_VERIFY(p_request->wLength == sizeof(audio_control_cur_1_t));
            mute[channelNum] = ((audio_control_cur_1_t *)pBuff)->bCur;
            return true;
        case AUDIO_FU_CTRL_VOLUME:
            TU_VERIFY(p_request->wLength == sizeof(audio_control_cur_2_t));
            volume[channelNum] = ((audio_control_cur_2_t *)pBuff)->bCur;
            return true;
        default:
            break;
        }
    }
    return false;
}

bool tud_audio_get_req_entity_cb(uint8_t rhport, tusb_control_request_t const *p_request) {
    (void)rhport;
    uint8_t channelNum = TU_U16_LOW(p_request->wValue);
    uint8_t ctrlSel = TU_U16_HIGH(p_request->wValue);
    uint8_t entityID = TU_U16_HIGH(p_request->wIndex);

    if (entityID == 2) {
        switch (ctrlSel) {
        case AUDIO_FU_CTRL_MUTE:
            return tud_control_xfer(rhport, p_request, &mute[channelNum], 1);
        case AUDIO_FU_CTRL_VOLUME:
            if (p_request->bRequest == AUDIO_CS_REQ_CUR) {
                return tud_control_xfer(rhport, p_request, &volume[channelNum], sizeof(volume[channelNum]));
            }
            break;
        default:
            break;
        }
    }

    if (entityID == 4) {
        switch (ctrlSel) {
        case AUDIO_CS_CTRL_SAM_FREQ:
            if (p_request->bRequest == AUDIO_CS_REQ_CUR) {
                return tud_control_xfer(rhport, p_request, &samp_freq, sizeof(samp_freq));
            }
            if (p_request->bRequest == AUDIO_CS_REQ_RANGE) {
                return tud_control_xfer(rhport, p_request, &sample_freq_rng, sizeof(sample_freq_rng));
            }
            break;
        case AUDIO_CS_CTRL_CLK_VALID:
            return tud_control_xfer(rhport, p_request, &clk_valid, sizeof(clk_valid));
        default:
            break;
        }
    }
    return false;
}
