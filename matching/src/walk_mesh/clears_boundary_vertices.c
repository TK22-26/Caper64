#include "geometry.h"

s32 clears_boundary_vertices(Triangle *face, Float3 *point, f32 radius)
{
    Float3 start, end;
    s32 inside;

    point->y = 0;
    inside = contains_float_xz(face, point);
    if (inside && face->neighborAB == -1) {
        start.x = face->a.x + face->ab.x * radius;
        start.y = 0;
        start.z = face->a.z + face->ab.z * radius;
        end.x = face->b.x + face->ab.x * radius;
        end.y = 0;
        end.z = face->b.z + face->ab.z * radius;
        inside = clockwise_or_collinear(start.x, start.z, end.x, end.z, point->x, point->z);
        if (!inside && distance_xz(&face->a, point) >= radius && distance_xz(&face->b, point) >= radius) {
            inside = 1;
        }
    }
    if (inside && face->neighborBC == -1) {
        start.x = face->b.x + face->bc.x * radius;
        start.y = 0;
        start.z = face->b.z + face->bc.z * radius;
        end.x = face->c.x + face->bc.x * radius;
        end.y = 0;
        end.z = face->c.z + face->bc.z * radius;
        inside = clockwise_or_collinear(start.x, start.z, end.x, end.z, point->x, point->z);
        if (!inside && distance_xz(&face->b, point) >= radius && distance_xz(&face->c, point) >= radius) {
            inside = 1;
        }
    }
    if (inside && face->neighborCA == -1) {
        start.x = face->a.x + face->ca.x * radius;
        start.y = 0;
        start.z = face->a.z + face->ca.z * radius;
        end.x = face->c.x + face->ca.x * radius;
        end.y = 0;
        end.z = face->c.z + face->ca.z * radius;
        inside = clockwise_or_collinear(end.x, end.z, start.x, start.z, point->x, point->z);
        if (!inside && distance_xz(&face->a, point) >= radius && distance_xz(&face->c, point) >= radius) {
            inside = 1;
        }
    }
    return inside;
}
