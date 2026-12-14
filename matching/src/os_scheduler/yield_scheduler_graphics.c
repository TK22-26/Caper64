#include "common.h"
#include "sdk/scheduler.h"

void yield_scheduler_graphics(Scheduler *scheduler)
{
    ScheduledTask *task = scheduler->sp;

    if (task->task.type == TASK_GRAPHICS) {
        task->state |= TASK_YIELD;
        request_task_yield();
    }
}
