#include "common.h"
#include "sdk/scheduler.h"

void add_scheduler_client(Scheduler *scheduler, SchedulerClient *client, MessageQueue *queue)
{
    u32 saved = change_interrupt_mask(1);

    client->queue = queue;
    client->next = scheduler->clients;
    scheduler->clients = client;
    change_interrupt_mask(saved);
}
