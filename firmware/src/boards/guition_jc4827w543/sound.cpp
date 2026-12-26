#include "../../hal/sound_hal.h"
#include "board.h"
#include "../../chime.h"
#include "../../ding.h"

namespace CLAWD_BOARD {

// NS4168, always on, on the shared chime engine: the same amp as the M5Stack
// Core2, with its soft envelope for a small speaker. The speaker itself is
// optional (JST connector); without one this is silent.
void sound_hal_init(void) {
    const ChimeConfig cfg = {
        -1 /* no MCLK */, SND_I2S_BCLK, SND_I2S_WS, SND_I2S_DOUT, -1 /* no mic */,
        SND_SAMPLE_RATE, 0 /* no codec */, SND_VOLUME, nullptr /* amp always on */,
        DING_SOFT
    };
    chime_init(cfg);
}

void sound_hal_tick(void)                   { chime_tick(); }
void sound_hal_chime(void)                  { chime_play(); }
void sound_hal_tune(float gain, int volume) { chime_tune(gain, volume); }

}  // namespace CLAWD_BOARD
