#include "scheduler.h"
#include "sequence/worker.h"

extern SceneClient gAudioSchedulerClient;
extern void *gAudioRetraceMessages[8], *gAudioTaskReplies[8];

void register_audio_queues(void *hooks)
{
    (void)hooks;
    create_message_queue(&gAudioRetraceQueue, gAudioRetraceMessages, 8);
    create_message_queue(&gAudioTaskReplyQueue, gAudioTaskReplies, 8);
    scheduler_add_client(&gSceneScheduler, &gAudioSchedulerClient, &gAudioRetraceQueue);
}
