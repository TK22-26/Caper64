#include "geometry.h"

s32 plane_height(Triangle *plane, Vector3 *point)
{
    return plane->height.xScale * point->x - plane->height.zScale * point->z - plane->height.offset;
}
