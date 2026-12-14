#include "sequence/worker.h"

u32 choose_audio_frame(u32 queued)
{
    if (queued > gAudioReserveSamples + FRAME_SAMPLES) {
        if (gFrameAdjustmentArmed) {
            gFrameAdjustmentArmed = 0;
            return gShortAudioFrameSamples;
        }
    } else if (queued < gAudioReserveSamples) {
        if (gFrameAdjustmentArmed) {
            gFrameAdjustmentArmed = 0;
            return gLongAudioFrameSamples;
        }
    } else {
        gFrameAdjustmentArmed = 1;
    }
    return gAudioFrameSamples;
}
