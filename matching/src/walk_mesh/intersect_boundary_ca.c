#include "geometry.h"

s32 intersect_boundary_ca(Triangle *face, Float3 *from, Float3 *to,
                          Float3 *hit, Float3 *normal, f32 radius)
{
    Float3 start, end;

    normal->x = face->ca.x;
    normal->y = 0;
    normal->z = face->ca.z;
    start.x = face->c.x;
    start.z = face->c.z;
    end.x = face->a.x;
    end.z = face->a.z;
    if (offset_edge_intersection(from, to, &start, &end, normal, hit, radius)) {
        return 1;
    }
    return edge_cap_intersection(from, to, &start, &end, normal, hit, radius);
}
