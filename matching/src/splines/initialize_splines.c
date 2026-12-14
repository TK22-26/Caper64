#include "geometry.h"
#include "heap.h"

s32 initialize_splines(SplineSet *collection)
{
    Spline *spline;
    s32 failed = 0;
    SplineSet *set = collection;
    u32 i;
    s32 j;

    spline = &set->first;
    for (i = 0; !failed && i < set->count; i++) {
        for (j = 0; !failed && j < spline->count; j++) {
            Vector3 *point = (Vector3 *)&spline->points[j];
            spline->points[j].x = point->x;
            spline->points[j].y = point->y;
            spline->points[j].z = point->z;
        }
        if (spline->flags & 2) {
            s32 count = spline->count;
            if (!(spline->flags & 1)) {
                count -= 2;
            }
            spline->lengths = resource_allocate(count * sizeof(f32));
            if (spline->lengths) {
                measure_spline(spline);
            } else {
                failed = 1;
            }
        }
        spline = (Spline *)((u8 *)spline + sizeof(Spline) + spline->count * sizeof(Float3));
    }
    return !failed;
}
