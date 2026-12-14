#include "common.h"
#include "sdk/kernel.h"

void detach_thread(Thread **queue, Thread *thread)
{
    Thread *current;

    while ((current = *queue) != NULL) {
        if (current == thread) {
            *queue = current->next;
            break;
        }
        queue = &current->next;
    }
}
