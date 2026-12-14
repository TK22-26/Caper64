#include "scheduler.h"

#include "heap.h"

void scheduler_add_client(SceneScheduler *scheduler, SceneClient *client, MessageQueue *queue)
{
    u32 mask = change_interrupt_mask(1);

    client->events = queue;
    client->next = scheduler->clients;
    scheduler->clients = client;
    change_interrupt_mask(mask);
}
