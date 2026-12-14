#include "common.h"
#include "scene_object.h"

s32 node_allocate_buffers(SceneNode *node)
{
    s32 allocated = 0;

    if (!node->spheres && node->data->counts.byShape.sphereCount) {
        node->spheres = resource_allocate(node->data->counts.byShape.sphereCount * sizeof(*node->spheres));
        allocated = 1;
    }
    if (!node->boxes && node->data->counts.byShape.boxCount) {
        node->boxes = resource_allocate(node->data->counts.byShape.boxCount * sizeof(*node->boxes));
        allocated = 1;
    }
    return allocated;
}
