#include "sequence/mixer.h"

void wait_for_audio_frame(void)
{
    void *frame;

    do {
        receive_message(&gAudioWorkerQueues->frames, &frame, BLOCK);
        receive_message(&gAudioWorkerQueues->frames, NULL, NO_BLOCK);
    } while (*(s16 *)frame != 1);
}
