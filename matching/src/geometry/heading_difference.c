#include "scene_object.h"

s16 heading_difference(s32 start, s32 end)
{
    s16 distance;
    s32 reverse;

    start &= 0xFFF;
    end &= 0xFFF;
    if (start > end) {
        distance = start - end;
        reverse = 1;
    } else {
        distance = end - start;
        reverse = 0;
    }
    if (distance > 0x800) {
        distance = 0x1000 - distance;
        reverse = !reverse;
    }
    if (!reverse) {
        return distance;
    }
    return -distance;
}
