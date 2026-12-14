#include "geometry.h"

u32 length_int3(Vector3 *point)
{
    f32 x = point->x;
    f32 y = point->y;
    f32 z = point->z;

    return (s32)sqrtf(x * x + y * y + z * z);
}
