#include "geometry.h"

s32 segment_intersection(f32 ax, f32 az, f32 bx, f32 bz, f32 cx, f32 cz, f32 dx, f32 dz,
                         f32 *hitX, f32 *hitZ)
{
    f32 aNumerator, aDenominator, bNumerator, bDenominator;
    f32 t, u;

    aNumerator = (dx - cx) * (az - cz) - (dz - cz) * (ax - cx);
    aDenominator = (dz - cz) * (bx - ax) - (dx - cx) * (bz - az);
    bNumerator = (bx - ax) * (az - cz) - (bz - az) * (ax - cx);
    bDenominator = (bx - ax) * (dz - cz) - (bz - az) * (dx - cx);
    if ((aDenominator != 0) & (bDenominator != 0)) {
        t = aNumerator / aDenominator;
        u = bNumerator / bDenominator;
        if (((t <= 1) & (t >= 0)) && ((u <= 1) & (u >= 0))) {
            *hitX = ax + t * (bx - ax);
            *hitZ = az + t * (bz - az);
            return 1;
        }
    }
    return 0;
}
