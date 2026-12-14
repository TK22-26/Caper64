#include "geometry.h"

s32 intersect_edge_ab(Triangle *face, Float3 *from, Float3 *to,
                      Float3 *hit, Float3 *normal, f32 radius)
{
    Float3 start, end;

    normal->x = face->ab.x;
    normal->y = 0;
    normal->z = face->ab.z;
    start.x = face->a.x;
    start.z = face->a.z;
    end.x = face->b.x;
    end.z = face->b.z;
    return offset_edge_intersection(from, to, &start, &end, normal, hit, radius);
}
