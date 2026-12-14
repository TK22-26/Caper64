#include "geometry.h"

void sample_cubic_spline(Spline *spline, s32 index, f32 t, Float3 *result)
{
    s32 a = wrapped_control_index(spline, index, -1);
    s32 b = index;
    s32 c = wrapped_control_index(spline, index, 1);
    s32 d = wrapped_control_index(spline, index, 2);

    /* Evaluate the uniform cubic B-spline weights in single precision. */
    f32 w0 = (((-t + 3) * t - 3) * t + 1) / 6;
    f32 w1 = ((t * 3 - 6) * t * t + 4) / 6;
    f32 w2 = (((t * -3 + 3) * t + 3) * t + 1) / 6;
    f32 w3 = t * t * t / 6;

    result->x = w0 * spline->points[a].x + w1 * spline->points[b].x +
                w2 * spline->points[c].x + w3 * spline->points[d].x;
    result->y = w0 * spline->points[a].y + w1 * spline->points[b].y +
                w2 * spline->points[c].y + w3 * spline->points[d].y;
    result->z = w0 * spline->points[a].z + w1 * spline->points[b].z +
                w2 * spline->points[c].z + w3 * spline->points[d].z;
}
