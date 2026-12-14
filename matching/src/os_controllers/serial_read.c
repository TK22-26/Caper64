#include "common.h"
#include "sdk/hardware.h"

s32 serial_read(u32 address, u32 *value)
{
    if (serial_busy()) {
        return -1;
    }
    *value = *(volatile u32 *)(address | 0xA0000000);
    return 0;
}
