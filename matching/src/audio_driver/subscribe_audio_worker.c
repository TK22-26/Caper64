#include "sequence/mixer.h"

void subscribe_audio_worker(void)
{
    D_800B0704 = allocate_mixer_bytes(sizeof(WorkerQueues));
    create_message_queue(&D_800B0704->frames, D_800B0704->frameSlots, 4);
    create_message_queue(&D_800B0704->replies, D_800B0704->replySlots, 4);
    add_scheduler_client(D_800B0700, &D_800B0704->client, &D_800B0704->frames);
}
