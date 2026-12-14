#include "common.h"
#include "contact.h"

s32 contact_resolve_motion(Vector3 *a, Vector3 *motionA, Vector3 *b, Vector3 *motionB, s32 weight)
{
    Vector3 axis, relative, result;
    Basis reflection;
    s32 complement;

    axis.x = b->x - a->x;
    axis.y = b->y - a->y;
    axis.z = b->z - a->z;
    relative.x = motionA->x - motionB->x;
    relative.y = motionA->y - motionB->y;
    relative.z = motionA->z - motionB->z;
    weight = (weight + 1) >> 8;
    if ((relative.x / 4096) * axis.x + (relative.y / 4096) * axis.y +
        (relative.z / 4096) * axis.z > 0) {
        rotation_about_axis(&axis, 2048, &reflection);
        transform_wide_q12(&reflection, &relative, &relative);
        complement = 256 - weight;
        result.x = (motionB->x * weight + (motionA->x + relative.x) * complement) / 256;
        result.y = (motionB->y * weight + (motionA->y + relative.y) * complement) / 256;
        result.z = (motionB->z * weight + (motionA->z + relative.z) * complement) / 256;
        motionA->x = (motionA->x * complement + (motionB->x - relative.x) * weight) / 256;
        motionA->y = (motionA->y * complement + (motionB->y - relative.y) * weight) / 256;
        motionA->z = (motionA->z * complement + (motionB->z - relative.z) * weight) / 256;
        *motionB = result;
        return 1;
    }
    return 0;
}
