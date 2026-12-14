#include "geometry.h"

#define ABS(value) ((value) < 0 ? -(value) : (value))

Triangle *find_floor_triangle(void *navigation, Vector3 *position)
{
    s32 bestHeight = 0, height;
    Triangle *best = NULL;
    u32 i;

    D_800B0640 = ((MeshIndex *)navigation)->triangles;
    for (i = 0; i < ((MeshIndex *)navigation)->count; i++) {
        if (contains_int_xz(&D_800B0640[i], position)) {
            if (best) {
                height = plane_height(&D_800B0640[i], position);
                if (ABS(height - position->y) < ABS(bestHeight - position->y)) {
                    best = &D_800B0640[i];
                    bestHeight = height;
                }
            } else {
                best = &D_800B0640[i];
                bestHeight = plane_height(best, position);
            }
        }
    }
    return best;
}
