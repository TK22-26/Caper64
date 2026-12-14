#include "common.h"
#include "sdk/kernel.h"

void destroy_system_thread(Thread *thread)
{
    Thread *prev;
    u32 mask = disable_interrupts();

    if (thread == NULL) {
        thread = RUNNING_THREAD;
    } else if (thread->state != THREAD_STOPPED) {
        detach_thread(thread->queue, thread);
    }

    if (ACTIVE_THREADS == thread) {
        ACTIVE_THREADS = thread->activeNext;
    } else {
        prev = ACTIVE_THREADS;
        while (prev->priority != -1) {
            if (prev->activeNext == thread) {
                prev->activeNext = thread->activeNext;
                break;
            }
            prev = prev->activeNext;
        }
    }
    if (thread == RUNNING_THREAD) {
        dispatch_thread();
    }
    restore_interrupts(mask);
}
