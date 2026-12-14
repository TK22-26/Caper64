#include "common.h"
#include "sdk/scheduler.h"

void scheduler_dp_done(Scheduler *scheduler)
{
    ScheduledTask *task = scheduler->dp;
    ScheduledTask *sp = NULL;
    ScheduledTask *dp = NULL;
    s32 available;

    scheduler->dp = NULL;
    task->state &= ~NEEDS_DP;
    complete_scheduler_task(scheduler, task);
    available = available_processors(scheduler);
    if (choose_scheduler_tasks(scheduler, &sp, &dp, available) != available) {
        dispatch_scheduler_tasks(scheduler, sp, dp);
    }
}
