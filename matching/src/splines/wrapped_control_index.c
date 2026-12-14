#include "geometry.h"

s32 wrapped_control_index(Spline *spline, s32 index, s32 delta)
{
    index += delta;
    if (index < 0) {
        index = spline->count + delta;
    } else {
        index %= spline->count;
    }
    return index;
}
