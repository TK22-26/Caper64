#include "geometry.h"

s32 clip_walk_segment(void *navigation, Triangle *face, Triangle **next, Vector3 *start, Vector3 *end)
{
    Float3 hit, delta, from, to;
    s32 blocked;

    gWalkMeshTriangles = ((MeshIndex *)navigation)->triangles;
    from.x = start->x;
    from.y = 0;
    from.z = start->z;
    to.x = end->x;
    to.y = 0;
    to.z = end->z;
    delta.x = to.x - from.x;
    delta.y = 0;
    delta.z = to.z - from.z;
    blocked = trace_walk_segment(face, next, &from, &to, &delta, &hit, -1);
    if (blocked) {
        end->x = hit.x;
        end->y = 0;
        end->z = hit.z;
    }
    return blocked;
}
