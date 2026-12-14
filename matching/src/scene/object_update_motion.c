#include "common.h"
#include "scene_object.h"

void object_update_motion(SceneObject *object)
{
    SceneNode *node;

    if (!object->transformsReady) {
        object_build_transforms(object);
    }
    if (!object->motionReady) {
        for (node = object->nodes; node; node = node->next) {
            if (node->data->counts.packed) {
                /* Prime the previous center when buffers are first created. */
                if (node_allocate_buffers(node)) {
                    node_update_motion(node);
                }
                node_update_motion(node);
            }
        }
        object->motionReady = 1;
    }
}
