#include "common.h"
#include "contact.h"

s32 contact_is_approaching(Vector3 *a, Vector3 *motionA, Vector3 *b, Vector3 *motionB)
{
    Vector3 separation, relative;

    separation.x = b->x - a->x;
    separation.y = b->y - a->y;
    separation.z = b->z - a->z;
    relative.x = motionA->x - motionB->x;
    relative.y = motionA->y - motionB->y;
    relative.z = motionA->z - motionB->z;

    return (relative.x / 4096) * separation.x +
           (relative.y / 4096) * separation.y +
           (relative.z / 4096) * separation.z > 0;
}
