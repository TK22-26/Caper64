#include "common.h"
#include "sdk/scheduler.h"

void resume_signal_processor(SignalTask *task)
{
    while (rsp_transfer_busy()) {
    }
    write_rsp_status(0x125);
}
