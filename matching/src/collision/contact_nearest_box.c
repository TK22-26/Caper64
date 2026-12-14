#include "common.h"
#include "contact.h"

s32 contact_nearest_box(Vector3 *point, Vector3 *center, Vector3 *extent, Basis *axes,
                        s32 *found, Vector3 *a, Vector3 *b)
{
    s32 updated;
    Vector3 local, nearest, delta;

    delta.x = point->x - center->x;
    delta.y = point->y - center->y;
    delta.z = point->z - center->z;
    transform_transposed_q12(axes, &delta, &local);

    if (local.x > extent->x) {
        delta.x = extent->x;
    } else if (local.x < -extent->x) {
        delta.x = -extent->x;
    } else {
        delta.x = local.x;
    }
    if (local.y > extent->y) {
        delta.y = extent->y;
    } else if (local.y < -extent->y) {
        delta.y = -extent->y;
    } else {
        delta.y = local.y;
    }
    if (local.z > extent->z) {
        delta.z = extent->z;
    } else if (local.z < -extent->z) {
        delta.z = -extent->z;
    } else {
        delta.z = local.z;
    }
    transform_q12(axes, &delta, &nearest);
    nearest.x += center->x;
    nearest.y += center->y;
    nearest.z += center->z;
    if (!*found) {
        *a = *point;
        *b = nearest;
        *found = 1;
        updated = 1;
    } else {
        updated = contact_keep_nearest(a, b, point, &nearest);
    }
    return updated;
}
