#include "geometry.h"

s32 contains_float_xz(Triangle *face, Float3 *point)
{
    if (clockwise_or_collinear(face->a.x, face->a.z, face->b.x, face->b.z, point->x, point->z)
        && clockwise_or_collinear(face->b.x, face->b.z, face->c.x, face->c.z, point->x, point->z)
        && clockwise_or_collinear(face->c.x, face->c.z, face->a.x, face->a.z, point->x, point->z)) {
        return 1;
    }
    return 0;
}
