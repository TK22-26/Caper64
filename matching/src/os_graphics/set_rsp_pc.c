#include "common.h"
#include "sdk/hardware.h"

s32 set_rsp_pc(u32 pc)
{
    if (!(SP_STATUS & 1)) {
        return -1;
    }
    SP_PC = pc;
    return 0;
}
