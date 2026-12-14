#include "common.h"
#include "sdk/kernel.h"

void start_thread(Thread *thread)
{
    u32 mask = disable_interrupts();

    switch (thread->state) {
    case THREAD_WAITING:
        thread->state = THREAD_RUNNABLE;
        enqueue_thread(&gRunQueue, thread);
        break;
    case THREAD_STOPPED:
        if (thread->queue == NULL || thread->queue == &gRunQueue) {
            thread->state = THREAD_RUNNABLE;
            enqueue_thread(&gRunQueue, thread);
        } else {
            thread->state = THREAD_WAITING;
            enqueue_thread(thread->queue, thread);
            enqueue_thread(&gRunQueue, pop_thread(thread->queue));
        }
        break;
    }

    if (gRunningThread == NULL) {
        dispatch_thread();
    } else if (gRunningThread->priority < gRunQueue->priority) {
        gRunningThread->state = THREAD_RUNNABLE;
        save_thread_context(&gRunQueue);
    }
    restore_interrupts(mask);
}
