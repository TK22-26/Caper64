#include "common.h"
#include "sdk/hardware.h"

s32 display_list_busy(void)
{
    u32 status = DP_STATUS;
    if (status & 0x100) {
        return 1;
    }
    return 0;
}
