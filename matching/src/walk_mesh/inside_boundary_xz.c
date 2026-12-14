#include "geometry.h"

s32 inside_boundary_xz(Triangle *face, Float3 *point, f32 radius)
{
    s32 inside = contains_float_xz(face, point);

    if (inside && face->neighborAB == -1) {
        inside = clockwise_or_collinear(face->a.x + face->ab.x * radius,
                                        face->a.z + face->ab.z * radius,
                                        face->b.x + face->ab.x * radius,
                                        face->b.z + face->ab.z * radius,
                                        point->x, point->z);
    }
    if (inside && face->neighborBC == -1) {
        inside = clockwise_or_collinear(face->b.x + face->bc.x * radius,
                                        face->b.z + face->bc.z * radius,
                                        face->c.x + face->bc.x * radius,
                                        face->c.z + face->bc.z * radius,
                                        point->x, point->z);
    }
    if (inside && face->neighborCA == -1) {
        inside = clockwise_or_collinear(face->c.x + face->ca.x * radius,
                                        face->c.z + face->ca.z * radius,
                                        face->a.x + face->ca.x * radius,
                                        face->a.z + face->ca.z * radius,
                                        point->x, point->z);
    }
    return inside;
}
