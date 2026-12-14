#include "common.h"
#include "sdk/kernel.h"

void set_thread_priority(Thread *thread, s32 priority)
{
    u32 mask = disable_interrupts();

    if (thread == NULL) {
        thread = RUNNING_THREAD;
    }
    if (thread->priority != priority) {
        thread->priority = priority;
        if (thread != RUNNING_THREAD && thread->state != THREAD_STOPPED) {
            detach_thread(thread->queue, thread);
            enqueue_thread(thread->queue, thread);
        }

        if (RUNNING_THREAD->priority < RUN_QUEUE->priority) {
            RUNNING_THREAD->state = THREAD_RUNNABLE;
            save_thread_context(&RUN_QUEUE);
        }
    }
    restore_interrupts(mask);
}
