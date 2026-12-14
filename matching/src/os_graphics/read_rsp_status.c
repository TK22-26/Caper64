#include "common.h"
#include "sdk/hardware.h"

u32 read_rsp_status(void)
{
    return SP_STATUS;
}
