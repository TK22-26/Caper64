#include "sequence/worker.h"

u32 choose_audio_frame(u32 queued)
{
    if (queued > D_800B08EC + FRAME_SAMPLES) {
        if (D_800903B0) {
            D_800903B0 = 0;
            return D_800B08E4;
        }
    } else if (queued < D_800B08EC) {
        if (D_800903B0) {
            D_800903B0 = 0;
            return D_800B08E8;
        }
    } else {
        D_800903B0 = 1;
    }
    return D_800B08E0;
}
