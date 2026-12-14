#include "common.h"
#include "scene_object.h"

void object_compute_radius(SceneObject *object)
{
    s32 largest;

    object->radius = 0;
    node_expand_radius(object->roots, 0, &object->radius);
    if (object->scale.x > object->scale.y) {
        largest = object->scale.x;
    } else {
        largest = object->scale.y;
    }
    if (largest < object->scale.z) {
        largest = object->scale.z;
    }
    object->radius = (object->radius * largest) >> 12;
}
