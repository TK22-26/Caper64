#include "common.h"
#include "sdk/scheduler.h"

void scheduler_event_loop(void *argument)
{
    Scheduler *scheduler = argument;
    SchedulerClient *client;
    void *event;

    for (;;) {
        receive_message(&scheduler->events, &event, BLOCK);
        switch ((s32)event) {
        case SCHED_RETRACE:
            scheduler_retrace(scheduler);
            break;
        case SCHED_SP:
            scheduler_sp_done(scheduler);
            break;
        case SCHED_DP:
            scheduler_dp_done(scheduler);
            break;
        case SCHED_RESET:
            for (client = scheduler->clients; client; client = client->next) {
                send_message(client->queue, &scheduler->reset, NO_BLOCK);
            }
            break;
        }
    }
}
