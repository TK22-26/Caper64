#include "geometry.h"

s32 trace_walk_segment(Triangle *face, Triangle **selected, Float3 *from, Float3 *to,
                       Float3 *movement, Float3 *hit, s32 entry)
{
    f32 x, z;
    s32 blocked = 0;

    *selected = face;
    if (!blocked && entry != 0 &&
        movement->x * face->ab.x + movement->z * face->ab.z < 0 &&
        segment_intersection(face->a.x, face->a.z, face->b.x, face->b.z,
                             from->x, from->z, to->x, to->z, &x, &z)) {
        if (face->neighborAB == -1) {
            hit->x = x + face->ab.x;
            hit->z = z + face->ab.z;
            *selected = face;
            blocked = 1;
        } else {
            blocked = trace_walk_segment(&gWalkMeshTriangles[face->neighborAB], selected, from, to,
                                         movement, hit, face->linkAB);
        }
    }
    if (!blocked && entry != 1 &&
        movement->x * face->bc.x + movement->z * face->bc.z < 0 &&
        segment_intersection(face->b.x, face->b.z, face->c.x, face->c.z,
                             from->x, from->z, to->x, to->z, &x, &z)) {
        if (face->neighborBC == -1) {
            hit->x = x + face->bc.x;
            hit->z = z + face->bc.z;
            *selected = face;
            blocked = 1;
        } else {
            blocked = trace_walk_segment(&gWalkMeshTriangles[face->neighborBC], selected, from, to,
                                         movement, hit, face->linkBC);
        }
    }
    if (!blocked && entry != 2 &&
        movement->x * face->ca.x + movement->z * face->ca.z < 0 &&
        segment_intersection(face->c.x, face->c.z, face->a.x, face->a.z,
                             from->x, from->z, to->x, to->z, &x, &z)) {
        if (face->neighborCA == -1) {
            hit->x = x + face->ca.x;
            hit->z = z + face->ca.z;
            *selected = face;
            blocked = 1;
        } else {
            blocked = trace_walk_segment(&gWalkMeshTriangles[face->neighborCA], selected, from, to,
                                         movement, hit, face->linkCA);
        }
    }
    return blocked;
}
