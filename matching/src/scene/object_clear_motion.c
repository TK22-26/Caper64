#include "scene_object.h"

void object_clear_motion(SceneObject *object)
{
    SceneNode *node;

    if (!object->transformsReady) {
        object_build_transforms(object);
    }
    for (node = object->nodes; node; node = node->next) {
        if (node->data->counts.packed) {
            node_allocate_buffers(node);
            node_clear_motion(node);
        }
    }
    object->motionReady = 0;
}
