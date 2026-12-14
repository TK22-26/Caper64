#include "common.h"

u16 pfs_sum(const u8 *bytes, s32 length)
{
    s32 i;
    u32 sum = 0;

    for (i = 0; i < length; i++) {
        sum += *bytes++;
    }
    return sum;
}
