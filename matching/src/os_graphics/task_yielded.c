#include "common.h"
#include "sdk/scheduler.h"

s32 task_yielded(SignalTask *task)
{
    u32 status = read_rsp_status();
    s32 yielded = (status & 0x100) != 0;

    if (status & 0x80) {
        task->flags |= yielded;
        task->flags &= ~2;
    }
    return yielded;
}
