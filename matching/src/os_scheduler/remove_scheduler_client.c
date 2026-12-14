#include "common.h"
#include "sdk/scheduler.h"

void remove_scheduler_client(Scheduler *scheduler, SchedulerClient *client)
{
    SchedulerClient *current = scheduler->clients;
    SchedulerClient *previous = NULL;
    u32 saved = change_interrupt_mask(1);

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
    change_interrupt_mask(saved);
}
