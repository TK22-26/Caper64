#include "sequence/worker.h"
#include "sequence/commands.h"

void subscribe_audio_worker(void *hooks)
{
    gAudioWorkerQueues = allocate_mixer_bytes(sizeof(WorkerQueues));
    create_message_queue(&gAudioWorkerQueues->frames, gAudioWorkerQueues->frameSlots, 4);
    create_message_queue(&gAudioWorkerQueues->replies, gAudioWorkerQueues->replySlots, 4);
    add_scheduler_client(gAudioWorkerScheduler, &gAudioWorkerQueues->client, &gAudioWorkerQueues->frames);
}
