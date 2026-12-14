#include "common.h"
#include "sdk/video.h"

void vi_set_features(u32 features)
{
    u32 mask = disable_interrupts();

    if (features & VI_GAMMA_ON) {
        gPendingVideo->control |= 8;
    }
    if (features & VI_GAMMA_OFF) {
        gPendingVideo->control &= ~8;
    }
    if (features & VI_GAMMA_DITHER_ON) {
        gPendingVideo->control |= 4;
    }
    if (features & VI_GAMMA_DITHER_OFF) {
        gPendingVideo->control &= ~4;
    }
    if (features & VI_DIVOT_ON) {
        gPendingVideo->control |= 16;
    }
    if (features & VI_DIVOT_OFF) {
        gPendingVideo->control &= ~16;
    }
    if (features & VI_DITHER_FILTER_ON) {
        gPendingVideo->control |= 0x10000;
        gPendingVideo->control &= ~0x300;
    }
    if (features & VI_DITHER_FILTER_OFF) {
        gPendingVideo->control &= ~0x10000;
        gPendingVideo->control |= gPendingVideo->mode->control & 0x300;
    }
    gPendingVideo->state |= VIDEO_FEATURES;
    restore_interrupts(mask);
}
