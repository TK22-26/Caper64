#include "common.h"
#include "scene_object.h"

s32 scale_by_fraction(s32 value, s32 numerator, s32 denominator);

s32 intersect_ground_plane(Vector3 *start, Vector3 *end, Vector3 *point)
{
    s32 hit = 0;

    if (start->y > 0) {
        if (end->y <= 0) {
            point->y = 0;
            point->x = start->x - scale_by_fraction(start->x - end->x, start->y, start->y - end->y);
            point->z = start->z - scale_by_fraction(start->z - end->z, start->y, start->y - end->y);
            hit = 1;
        }
    } else if (start->y < 0) {
        if (end->y >= 0) {
            point->y = 0;
            point->x = start->x - scale_by_fraction(start->x - end->x, start->y, start->y - end->y);
            point->z = start->z - scale_by_fraction(start->z - end->z, start->y, start->y - end->y);
            hit = 1;
        }
    } else {
        *point = *start;
        hit = 1;
    }
    return hit;
}
