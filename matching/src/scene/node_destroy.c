#include "scene_object.h"

void node_destroy(SceneNode *node)
{
    node_release_buffers(node);
    if (node->buffer) {
        resource_deallocate(node->buffer);
    }
    resource_deallocate(node);
}
