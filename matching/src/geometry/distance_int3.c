#include "geometry.h"

s32 distance_int3(Vector3 *a, Vector3 *b)
{
    Vector3 delta;

    delta.x = a->x - b->x;
    delta.y = a->y - b->y;
    delta.z = a->z - b->z;
    return sqrtf((f32)delta.x * delta.x + (f32)delta.y * delta.y + (f32)delta.z * delta.z);
}
