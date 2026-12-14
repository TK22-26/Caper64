#include "common.h"
#include "sdk/hardware.h"

s32 reset_rsp_pc(void)
{
    return set_rsp_pc(0);
}
