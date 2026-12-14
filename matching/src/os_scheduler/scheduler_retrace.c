#include "common.h"
#include "sdk/scheduler.h"

void scheduler_retrace(Scheduler *scheduler)
{
    ScheduledTask *task;
    ScheduledTask *sp = NULL;
    ScheduledTask *dp = NULL;
    SchedulerClient *client;
    s32 available;

    scheduler->frames++;
    while (receive_message(&scheduler->commands, (void **)&task, NO_BLOCK) != -1) {
        enqueue_scheduler_task(scheduler, task);
    }
    if (scheduler->audioPending && scheduler->sp) {
        yield_scheduler_graphics(scheduler);
    } else {
        available = available_processors(scheduler);
        if (choose_scheduler_tasks(scheduler, &sp, &dp, available) != available) {
            dispatch_scheduler_tasks(scheduler, sp, dp);
        }
    }
    for (client = scheduler->clients; client; client = client->next) {
        send_message(client->queue, &scheduler->retrace, NO_BLOCK);
    }
}
