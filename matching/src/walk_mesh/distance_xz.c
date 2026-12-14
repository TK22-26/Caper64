#include "geometry.h"

f32 distance_xz(Float3 *a, Float3 *b)
{
    Float3 delta;

    delta.x = a->x - b->x;
    delta.z = a->z - b->z;
    return sqrtf(delta.x * delta.x + delta.z * delta.z);
}
