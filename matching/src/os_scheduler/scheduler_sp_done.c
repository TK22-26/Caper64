#include "common.h"
#include "sdk/scheduler.h"

void scheduler_sp_done(Scheduler *scheduler)
{
    ScheduledTask *task = scheduler->sp;
    ScheduledTask *sp = NULL;
    ScheduledTask *dp = NULL;
    s32 available;

    scheduler->sp = NULL;
    if ((task->state & TASK_YIELD) && task_yielded(&task->task)) {
        task->state |= TASK_YIELDED;
        if ((task->flags & TASK_TYPE_MASK) == NEEDS_BOTH) {
            task->next = scheduler->graphics;
            scheduler->graphics = task;
            if (!scheduler->graphicsTail) {
                scheduler->graphicsTail = task;
            }
        }
    } else {
        task->state &= ~NEEDS_SP;
        complete_scheduler_task(scheduler, task);
    }
    available = available_processors(scheduler);
    if (choose_scheduler_tasks(scheduler, &sp, &dp, available) != available) {
        dispatch_scheduler_tasks(scheduler, sp, dp);
    }
}
