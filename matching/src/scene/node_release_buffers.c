#include "scene_object.h"

void node_release_buffers(SceneNode *node)
{
    if (node->spheres) {
        resource_deallocate(node->spheres);
        node->spheres = NULL;
    }
    if (node->boxes) {
        resource_deallocate(node->boxes);
        node->boxes = NULL;
    }
}
