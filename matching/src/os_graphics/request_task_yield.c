#include "common.h"
#include "sdk/hardware.h"

void request_task_yield(void)
{
    write_rsp_status(0x400);
}
