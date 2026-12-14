#include "geometry.h"

void measure_spline(Spline *spline)
{
    Float3 previous, current;
    u32 first = 0;
    u32 limit = spline->count;
    u32 i;
    f32 t, length;

    if (!(spline->flags & 1)) {
        first = 1;
        limit -= 2;
    }
    for (i = first; i < limit; i++) {
        length = 0.0f;
        sample_cubic_spline(spline, i, 0.0f, &previous);
        for (t = 0.0f; t <= 1.0f; t += 1.0f / 16.0f) {
            sample_cubic_spline(spline, i, t, &current);
            length += distance_float3(&previous, &current);
            previous = current;
        }
        spline->lengths[i] = length;
    }
}
