#include "common.h"
#include "scene_object.h"

void object_average_position(SceneObject *object, Vector3 *average)
{
    s32 count = 0;

    average->x = average->y = average->z = 0;
    while (object) {
        average->x += object->position.x;
        average->y += object->position.y;
        average->z += object->position.z;
        object = object->sortNext;
        count++;
    }
    if (count) {
        average->x /= count;
        average->y /= count;
        average->z /= count;
    }
}
