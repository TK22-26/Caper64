#include "common.h"
#include "scheduler.h"

void scheduler_remove_client(SceneScheduler *scheduler, SceneClient *client)
{
    u32 mask = change_interrupt_mask(1);
    SceneClient *current = scheduler->clients;
    SceneClient *previous = NULL;

    while (current) {
        if (current == client) {
            if (previous) {
                previous->next = current->next;
            } else {
                scheduler->clients = current->next;
            }
            break;
        }
        previous = current;
        current = current->next;
    }
    change_interrupt_mask(mask);
}
