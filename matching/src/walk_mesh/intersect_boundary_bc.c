#include "geometry.h"

s32 intersect_boundary_bc(Triangle *face, Float3 *from, Float3 *to,
                          Float3 *hit, Float3 *normal, f32 radius)
{
    Float3 start, end;

    normal->x = face->bc.x;
    normal->y = 0;
    normal->z = face->bc.z;
    start.x = face->b.x;
    start.z = face->b.z;
    end.x = face->c.x;
    end.z = face->c.z;
    if (offset_edge_intersection(from, to, &start, &end, normal, hit, radius)) {
        return 1;
    }
    return edge_cap_intersection(from, to, &start, &end, normal, hit, radius);
}
