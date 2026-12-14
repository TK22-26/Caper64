#include "common.h"
#include "contact.h"

s32 contact_nearest_sphere(Vector3 *point, Vector3 *center, s32 radius, s32 *found,
                           Vector3 *a, Vector3 *b)
{
    Vector3 delta, nearest;
    s32 distance;

    delta.x = point->x - center->x;
    delta.y = point->y - center->y;
    delta.z = point->z - center->z;
    distance = length_int3(&delta);
    if (distance <= radius) {
        nearest = *point;
    } else {
        nearest.x = center->x + delta.x * radius / distance;
        nearest.y = center->y + delta.y * radius / distance;
        nearest.z = center->z + delta.z * radius / distance;
    }
    if (*found) {
        return contact_keep_nearest(a, b, point, &nearest);
    } else {
        *a = *point;
        *b = nearest;
        *found = 1;
        return 1;
    }
}
