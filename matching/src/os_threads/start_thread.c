#include "common.h"
#include "sdk/kernel.h"

void start_thread(Thread *thread)
{
    u32 mask = disable_interrupts();

    switch (thread->state) {
    case THREAD_WAITING:
        thread->state = THREAD_RUNNABLE;
        enqueue_thread(&RUN_QUEUE, thread);
        break;
    case THREAD_STOPPED:
        if (thread->queue == NULL || thread->queue == &RUN_QUEUE) {
            thread->state = THREAD_RUNNABLE;
            enqueue_thread(&RUN_QUEUE, thread);
        } else {
            thread->state = THREAD_WAITING;
            enqueue_thread(thread->queue, thread);
            enqueue_thread(&RUN_QUEUE, pop_thread(thread->queue));
        }
        break;
    }

    if (RUNNING_THREAD == NULL) {
        dispatch_thread();
    } else if (RUNNING_THREAD->priority < RUN_QUEUE->priority) {
        RUNNING_THREAD->state = THREAD_RUNNABLE;
        save_thread_context(&RUN_QUEUE);
    }
    restore_interrupts(mask);
}
