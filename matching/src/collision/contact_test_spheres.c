#include "common.h"
#include "contact.h"

s32 contact_test_spheres(Vector3 *a, Vector3 *b, s32 radiusA, s32 radiusB)
{
    Vector3 delta;
    s32 radius;

    delta.x = a->x - b->x;
    delta.y = a->y - b->y;
    delta.z = a->z - b->z;
    square_components(&delta, &delta);
    radius = radiusA + radiusB;
    return (u32)(delta.x + delta.y + delta.z) < (u32)(radius * radius);
}
