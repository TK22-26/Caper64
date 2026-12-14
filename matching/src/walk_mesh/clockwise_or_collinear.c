#include "geometry.h"

s32 clockwise_or_collinear(f32 ax, f32 az, f32 bx, f32 bz, f32 cx, f32 cz)
{
    return (cz - az) * (bx - ax) - (cx - ax) * (bz - az) <= 0.0;
}
