#include "geometry.h"

#define ABS(value) ((value) < 0 ? -(value) : (value))

Triangle *find_floor_triangle(void *navigation, Vector3 *position)
{
    s32 bestHeight = 0, height;
    Triangle *best = NULL;
    u32 i;

    gWalkMeshTriangles = ((MeshIndex *)navigation)->triangles;
    for (i = 0; i < ((MeshIndex *)navigation)->count; i++) {
        if (contains_int_xz(&gWalkMeshTriangles[i], position)) {
            if (best) {
                height = plane_height(&gWalkMeshTriangles[i], position);
                if (ABS(height - position->y) < ABS(bestHeight - position->y)) {
                    best = &gWalkMeshTriangles[i];
                    bestHeight = height;
                }
            } else {
                best = &gWalkMeshTriangles[i];
                bestHeight = plane_height(best, position);
            }
        }
    }
    return best;
}
