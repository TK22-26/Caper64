#include "common.h"
#include "sdk/kernel.h"

void yield_running_thread(void)
{
    u32 mask = disable_interrupts();
    gRunningThread->state = THREAD_RUNNABLE;
    save_thread_context(&gRunQueue);
    restore_interrupts(mask);
}
