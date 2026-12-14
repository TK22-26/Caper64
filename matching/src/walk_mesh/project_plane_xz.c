#include "geometry.h"

void project_plane_xz(Triangle *face, Vector3 *point, Vector3 *result)
{
    result->x = (s16)(face->u.xScale * point->x - face->u.zScale * point->z - face->u.offset);
    result->z = (s16)(face->v.xScale * point->x - face->v.zScale * point->z - face->v.offset);
}
