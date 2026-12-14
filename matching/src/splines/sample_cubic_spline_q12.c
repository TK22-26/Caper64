#include "geometry.h"

void sample_cubic_spline_q12(Spline *spline, s32 index, u32 t, Vector3 *result)
{
    Float3 sample;

    sample_cubic_spline(spline, index, (f32)t / 4096.0f, &sample);
    result->x = sample.x;
    result->y = sample.y;
    result->z = sample.z;
}
