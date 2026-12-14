#include "common.h"
#include "contact.h"

s32 contact_test_sphere_box(Vector3 *sphere, Vector3 *box, s32 radius,
                            Vector3 *extent, Basis *axes)
{
    Vector3 local, delta;
    s32 distance;

    delta.x = sphere->x - box->x;
    delta.y = sphere->y - box->y;
    delta.z = sphere->z - box->z;
    transform_transposed_q12(axes, &delta, &local);
    if (local.x + radius > -extent->x && local.x - radius < extent->x &&
        local.y + radius > -extent->y && local.y - radius < extent->y &&
        local.z + radius > -extent->z && local.z - radius < extent->z) {
        distance = 0;
        if (local.x < -extent->x) {
            distance += (local.x + extent->x) * (local.x + extent->x);
        } else if (local.x > extent->x) {
            distance += (local.x - extent->x) * (local.x - extent->x);
        }
        if (local.y < -extent->y) {
            distance += (local.y + extent->y) * (local.y + extent->y);
        } else if (local.y > extent->y) {
            distance += (local.y - extent->y) * (local.y - extent->y);
        }
        if (local.z < -extent->z) {
            distance += (local.z + extent->z) * (local.z + extent->z);
        } else if (local.z > extent->z) {
            distance += (local.z - extent->z) * (local.z - extent->z);
        }
        if (distance <= radius * radius) {
            return 1;
        }
    }
    return 0;
}
