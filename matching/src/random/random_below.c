#include "common.h"
#include "room_actors.h"

s32 random_below(s32 limit)
{
    gRandomState = (gRandomState * 0x7C4D + 0x3619) & 0xFFFF;
    return ((s32)gRandomState * limit) / 0x10000;
}
