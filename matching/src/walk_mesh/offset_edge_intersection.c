#include "geometry.h"

s32 offset_edge_intersection(Float3 *from, Float3 *to, Float3 *a, Float3 *b,
                             Float3 *normal, Float3 *hit, f32 radius)
{
    Float3 start, end;
    f32 aNumerator, aDenominator, bNumerator, bDenominator;
    f32 t, u;

    /* Expand the boundary by one unit along each tangent. */
    start.x = a->x + normal->x * radius + normal->z;
    start.z = a->z + normal->z * radius - normal->x;
    end.x = b->x + normal->x * radius - normal->z;
    end.z = b->z + normal->z * radius + normal->x;
    aNumerator = (end.x - start.x) * (from->z - start.z) - (end.z - start.z) * (from->x - start.x);
    aDenominator = (end.z - start.z) * (to->x - from->x) - (end.x - start.x) * (to->z - from->z);
    bNumerator = (to->x - from->x) * (from->z - start.z) - (to->z - from->z) * (from->x - start.x);
    bDenominator = (to->x - from->x) * (end.z - start.z) - (to->z - from->z) * (end.x - start.x);
    if ((aDenominator != 0) & (bDenominator != 0)) {
        t = aNumerator / aDenominator;
        u = bNumerator / bDenominator;
        if (((t <= 1) & (t >= 0)) && ((u <= 1) & (u >= 0))) {
            hit->x = from->x + t * (to->x - from->x);
            hit->y = 0;
            hit->z = from->z + t * (to->z - from->z);
            return 1;
        }
    }
    return 0;
}
