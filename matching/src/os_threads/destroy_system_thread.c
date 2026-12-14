#include "common.h"
#include "sdk/kernel.h"

void destroy_system_thread(Thread *thread)
{
    Thread *prev;
    u32 mask = disable_interrupts();

    if (thread == NULL) {
        thread = gRunningThread;
    } else if (thread->state != THREAD_STOPPED) {
        detach_thread(thread->queue, thread);
    }

    if (gActiveThreads == thread) {
        gActiveThreads = thread->activeNext;
    } else {
        prev = gActiveThreads;
        while (prev->priority != -1) {
            if (prev->activeNext == thread) {
                prev->activeNext = thread->activeNext;
                break;
            }
            prev = prev->activeNext;
        }
    }
    if (thread == gRunningThread) {
        dispatch_thread();
    }
    restore_interrupts(mask);
}
