#include "common.h"
#include "sdk/kernel.h"

void set_thread_priority(Thread *thread, s32 priority)
{
    u32 mask = disable_interrupts();

    if (thread == NULL) {
        thread = gRunningThread;
    }
    if (thread->priority != priority) {
        thread->priority = priority;
        if (thread != gRunningThread && thread->state != THREAD_STOPPED) {
            detach_thread(thread->queue, thread);
            enqueue_thread(thread->queue, thread);
        }

        if (gRunningThread->priority < gRunQueue->priority) {
            gRunningThread->state = THREAD_RUNNABLE;
            save_thread_context(&gRunQueue);
        }
    }
    restore_interrupts(mask);
}
