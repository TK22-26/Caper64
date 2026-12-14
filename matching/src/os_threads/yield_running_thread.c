#include "common.h"
#include "sdk/kernel.h"

void yield_running_thread(void)
{
    u32 mask = disable_interrupts();
    RUNNING_THREAD->state = THREAD_RUNNABLE;
    save_thread_context(&RUN_QUEUE);
    restore_interrupts(mask);
}
