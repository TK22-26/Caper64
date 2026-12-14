#include "geometry.h"

#define ON_SEGMENT(t) ((t) >= 0 && (t) <= 1)
#define TEST_CAP(center) { \
    count = line_circle_roots(from, to, center, radius, &first, &second); \
    if (count) { \
        if (count == 1) { \
            if (ON_SEGMENT(first)) { \
                t = first; \
                found = 1; \
            } \
        } else if (ON_SEGMENT(first) && ON_SEGMENT(second)) { \
            if (first < second) { \
                t = first; \
                found = 1; \
            } else { \
                t = second; \
                found = 1; \
            } \
        } else if (ON_SEGMENT(first)) { \
            t = first; \
            found = 1; \
        } else if (ON_SEGMENT(second)) { \
            t = second; \
            found = 1; \
        } \
        if (found) { \
            hit->x = from->x + t * (to->x - from->x); \
            hit->y = 0; \
            hit->z = from->z + t * (to->z - from->z); \
            normal->x = hit->x - center->x; \
            normal->y = 0; \
            normal->z = hit->z - center->z; \
            normalize_float3(normal, normal); \
        } \
    } \
}

s32 edge_cap_intersection(Float3 *from, Float3 *to, Float3 *a, Float3 *b,
                          Float3 *normal, Float3 *hit, f32 radius)
{
    s32 found = 0, count;
    /* Every path that sets found also sets t before computing the hit. */
    f32 first, second, t;

    TEST_CAP(a);
    if (!found) {
        TEST_CAP(b);
    }
    return found;
}
