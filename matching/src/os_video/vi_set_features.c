#include "common.h"
#include "sdk/video.h"

void vi_set_features(u32 features)
{
    u32 mask = disable_interrupts();

    if (features & VI_GAMMA_ON) {
        PENDING_VIDEO->control |= 8;
    }
    if (features & VI_GAMMA_OFF) {
        PENDING_VIDEO->control &= ~8;
    }
    if (features & VI_GAMMA_DITHER_ON) {
        PENDING_VIDEO->control |= 4;
    }
    if (features & VI_GAMMA_DITHER_OFF) {
        PENDING_VIDEO->control &= ~4;
    }
    if (features & VI_DIVOT_ON) {
        PENDING_VIDEO->control |= 16;
    }
    if (features & VI_DIVOT_OFF) {
        PENDING_VIDEO->control &= ~16;
    }
    if (features & VI_DITHER_FILTER_ON) {
        PENDING_VIDEO->control |= 0x10000;
        PENDING_VIDEO->control &= ~0x300;
    }
    if (features & VI_DITHER_FILTER_OFF) {
        PENDING_VIDEO->control &= ~0x10000;
        PENDING_VIDEO->control |= PENDING_VIDEO->mode->control & 0x300;
    }
    PENDING_VIDEO->state |= VIDEO_FEATURES;
    restore_interrupts(mask);
}
