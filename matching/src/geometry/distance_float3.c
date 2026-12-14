#include "geometry.h"

f32 distance_float3(Float3 *a, Float3 *b)
{
    Float3 delta;

    delta.x = a->x - b->x;
    delta.y = a->y - b->y;
    delta.z = a->z - b->z;
    return sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
}
