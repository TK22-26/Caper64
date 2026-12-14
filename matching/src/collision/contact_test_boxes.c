#include "common.h"
#include "contact.h"

s32 abs(s32 value);

/* Opposite corners have the same projected magnitude. Four transforms
 * give all three half-extents in the other box's coordinate system. */
#define PROJECT_BOX(src, dest, extent, srcAxes, destAxes) {       \
    delta.x = (src)->x - (dest)->x;                               \
    delta.y = (src)->y - (dest)->y;                               \
    delta.z = (src)->z - (dest)->z;                               \
    transform_transposed_q12(destAxes, &delta, &local);           \
    maxZ = maxY = maxX = 0;                                       \
    multiply_transposed_basis(destAxes, srcAxes, &axes);          \
    delta = *(extent);                                            \
    transform_q12(&axes, &delta, &corners[0]);                    \
    delta.x = -delta.x;                                           \
    transform_q12(&axes, &delta, &corners[1]);                    \
    delta.z = -delta.z;                                           \
    transform_q12(&axes, &delta, &corners[2]);                    \
    delta.x = -delta.x;                                           \
    transform_q12(&axes, &delta, &corners[3]);                    \
    for (i = 0; i < 4; i++) {                                     \
        corners[i].x = abs(corners[i].x);                         \
        corners[i].y = abs(corners[i].y);                         \
        corners[i].z = abs(corners[i].z);                         \
        if (corners[i].x > maxX) {                                \
            maxX = corners[i].x;                                  \
        }                                                         \
        if (corners[i].y > maxY) {                                \
            maxY = corners[i].y;                                  \
        }                                                         \
        if (corners[i].z > maxZ) {                                \
            maxZ = corners[i].z;                                  \
        }                                                         \
    }                                                             \
}

s32 contact_test_boxes(Vector3 *a, Vector3 *b, Vector3 *extentA, Vector3 *extentB,
                       Basis *axesA, Basis *axesB)
{
    Vector3 corners[4], local, delta;
    Basis axes;
    s32 maxX, maxY, maxZ, i;

    PROJECT_BOX(a, b, extentA, axesA, axesB);
    if (local.x + maxX > -extentB->x && local.x - maxX < extentB->x &&
        local.y + maxY > -extentB->y && local.y - maxY < extentB->y &&
        local.z + maxZ > -extentB->z && local.z - maxZ < extentB->z) {
        PROJECT_BOX(b, a, extentB, axesB, axesA);
        if (local.x + maxX > -extentA->x && local.x - maxX < extentA->x &&
            local.y + maxY > -extentA->y && local.y - maxY < extentA->y &&
            local.z + maxZ > -extentA->z && local.z - maxZ < extentA->z) {
            return 1;
        }
    }
    return 0;
}
