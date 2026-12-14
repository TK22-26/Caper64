#include "common.h"
#include "sdk/hardware.h"

s32 submit_display_list(void *list, u64 size)
{
    u32 status;

    if (display_list_busy()) {
        return -1;
    }
    DP_STATUS = 1;
    do {
        status = DP_STATUS;
    } while (status & 1);
    DP_START = guest_physical_address(list);
    DP_END = guest_physical_address(list) + size;
    return 0;
}
