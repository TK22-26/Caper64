#include "common.h"
#include "scheduler.h"

void scheduler_wait_framebuffer(SceneScheduler *scheduler, ScheduledTask *task)
{
    SceneClient client;
    void *message = NULL;
    void *buffer = task->framebuffer;

    while (current_framebuffer() == buffer || pending_framebuffer() == buffer) {
        scheduler_add_client(scheduler, &client, &scheduler->ready);
        receive_message(&scheduler->ready, &message, BLOCK);
        scheduler_remove_client(scheduler, &client);
    }
}
