#include "geometry.h"

void separate_from_walls(void *navigation, Triangle *current, Vector3 *point, Vector3 *out, s32 range)
{
    Triangle *face;
    Float3 hit, center, probe;
    f32 radius = range;

    (void)navigation;
    center.x = point->x;
    center.z = point->z;
    face = current;
    /* Leave two units of clearance after pushing the actor back off a wall. */
    if (face->neighborAB == -1) {
        probe.x = center.x + -face->ab.x * radius;
        probe.z = center.z + -face->ab.z * radius;
        if (segment_intersection(face->a.x, face->a.z, face->b.x, face->b.z,
                                 center.x, center.z, probe.x, probe.z, &hit.x, &hit.z)) {
            f32 overlap = radius - distance_xz(&hit, &center);
            center.x = center.x + face->ab.x * overlap + face->ab.x * 2;
            center.z = center.z + face->ab.z * overlap + face->ab.z * 2;
        }
    }
    if (face->neighborBC == -1) {
        probe.x = center.x + -face->bc.x * radius;
        probe.z = center.z + -face->bc.z * radius;
        if (segment_intersection(face->b.x, face->b.z, face->c.x, face->c.z,
                                 center.x, center.z, probe.x, probe.z, &hit.x, &hit.z)) {
            f32 overlap = radius - distance_xz(&hit, &center);
            center.x = center.x + face->bc.x * overlap + face->bc.x * 2;
            center.z = center.z + face->bc.z * overlap + face->bc.z * 2;
        }
    }
    if (face->neighborCA == -1) {
        probe.x = center.x + -face->ca.x * radius;
        probe.z = center.z + -face->ca.z * radius;
        if (segment_intersection(face->c.x, face->c.z, face->a.x, face->a.z,
                                 center.x, center.z, probe.x, probe.z, &hit.x, &hit.z)) {
            f32 overlap = radius - distance_xz(&hit, &center);
            center.x = center.x + face->ca.x * overlap + face->ca.x * 2;
            center.z = center.z + face->ca.z * overlap + face->ca.z * 2;
        }
    }
    out->x = center.x;
    out->z = center.z;
}
