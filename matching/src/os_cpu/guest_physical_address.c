#include "common.h"
#include "sdk/hardware.h"

u32 probe_virtual_address(void *address);

u32 guest_physical_address(void *address)
{
    if ((u32)address >= 0x80000000 && (u32)address < 0xA0000000) {
        return (u32)address & 0x1FFFFFFF;
    }
    if ((u32)address >= 0xA0000000 && (u32)address < 0xC0000000) {
        return (u32)address & 0x1FFFFFFF;
    }
    return probe_virtual_address(address);
}
