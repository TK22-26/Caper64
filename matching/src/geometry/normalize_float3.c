#include "geometry.h"

void normalize_float3(Float3 *in, Float3 *out)
{
    f32 x = in->x;
    f32 y = in->y;
    f32 z = in->z;
    f32 scale;

    if (!x && !y && !z) {
        out->x = in->x;
        out->y = in->y;
        out->z = in->z;
        return;
    }
    scale = 1.0 / sqrtf(x * x + y * y + z * z);
    out->x = x * scale;
    out->y = y * scale;
    out->z = z * scale;
}
