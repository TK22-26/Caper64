#include "common.h"
#include "sdk/hardware.h"

s32 serial_busy(void)
{
    return (SI_STATUS & 3) != 0;
}
