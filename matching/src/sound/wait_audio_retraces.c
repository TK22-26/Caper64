#include "scheduler.h"
#include "sequence/worker.h"

void wait_audio_retraces(void)
{
    void *message;

    do {
        receive_message(&gAudioRetraceQueue, &message, BLOCK);
    } while (*(s16 *)message != SCENE_RETRACE);
    do {
        receive_message(&gAudioRetraceQueue, &message, BLOCK);
        receive_message(&gAudioRetraceQueue, NULL, NO_BLOCK);
    } while (*(s16 *)message != SCENE_RETRACE);
}
