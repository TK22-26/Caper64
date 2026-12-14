#include "geometry.h"

#include "heap.h"

void free_spline_lengths(SplineSet *set)
{
    Spline *spline = &set->first;
    u32 i;

    for (i = 0; i < set->count; i++) {
        if (spline->flags & 2) {
            resource_deallocate(spline->lengths);
        }
        spline = (Spline *)((u8 *)spline + sizeof(Spline) + spline->count * sizeof(Float3));
    }
}
