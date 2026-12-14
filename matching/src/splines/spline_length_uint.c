#include "geometry.h"

u32 spline_length_uint(Spline *spline, s32 index)
{
    if (spline->flags & 2) {
        return spline->lengths[index];
    } else {
        return 0;
    }
}
