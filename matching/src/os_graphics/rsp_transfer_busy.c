#include "common.h"
#include "sdk/hardware.h"

s32 rsp_transfer_busy(void)
{
    return (SP_STATUS & 0x1C) != 0;
}
