#include "common.h"
#include "scene_object.h"

void object_build_transforms(SceneObject *object)
{
    Basis scale, transform;

    diagonal_scale_basis(&object->scale, &scale);
    scaled_rotation_q12(&object->angles, &object->scale, &transform);
    transform.row[3][0] = object->position.x << 12;
    transform.row[3][1] = object->position.y << 12;
    transform.row[3][2] = object->position.z << 12;
    node_build_transforms(object->roots, &transform, &scale);
    object->transformsReady = 1;
    object->motionReady = 0;
}
