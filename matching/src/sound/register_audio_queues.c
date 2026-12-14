#include "scheduler.h"
#include "sequence/worker.h"

extern SceneClient D_800947E4;
extern void *D_80094820[8], *D_80094840[8];

void register_audio_queues(void *hooks)
{
    (void)hooks;
    create_message_queue(&D_800947F0, D_80094820, 8);
    create_message_queue(&D_80094808, D_80094840, 8);
    scheduler_add_client(&D_800C0E20, &D_800947E4, &D_800947F0);
}
