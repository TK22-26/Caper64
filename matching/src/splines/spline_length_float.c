#include "geometry.h"

f32 spline_length_float(Spline *spline, s32 index)
{
    f32 length;
    if (!(spline->flags & 2)) {
        length = 0.0f;
    } else {
        length = spline->lengths[index];
    }
    return length;
}
