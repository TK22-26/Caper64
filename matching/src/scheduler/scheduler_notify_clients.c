#include "scheduler.h"

void scheduler_notify_clients(SceneScheduler *scheduler, void *message)
{
    SceneClient *client;

    for (client = scheduler->clients; client; client = client->next) {
        send_message(client->events, message, NO_BLOCK);
    }
}
