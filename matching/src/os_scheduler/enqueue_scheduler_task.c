#include "common.h"
#include "sdk/scheduler.h"

void enqueue_scheduler_task(Scheduler *scheduler, ScheduledTask *task)
{
    if (task->task.type == TASK_AUDIO) {
        if (scheduler->audioTail) {
            scheduler->audioTail->next = task;
        } else {
            scheduler->audio = task;
        }
        scheduler->audioTail = task;
        scheduler->audioPending = 1;
    } else {
        if (scheduler->graphicsTail) {
            scheduler->graphicsTail->next = task;
        } else {
            scheduler->graphics = task;
        }
        scheduler->graphicsTail = task;
    }
    task->next = NULL;
    task->state = task->flags & NEEDS_BOTH;
}
