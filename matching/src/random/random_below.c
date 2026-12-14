#include "common.h"

extern u32 D_800900B0;

s32 random_below(s32 limit)
{
    D_800900B0 = (D_800900B0 * 0x7C4D + 0x3619) & 0xFFFF;
    return ((s32)D_800900B0 * limit) / 0x10000;
}
