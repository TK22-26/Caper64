#include "common.h"
#include "sdk/kernel.h"

s32 get_thread_priority(Thread *thread)
{
    if (thread == NULL) {
        thread = gRunningThread;
    }
    return thread->priority;
}
