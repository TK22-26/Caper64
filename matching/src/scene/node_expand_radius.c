#include "common.h"
#include "scene_object.h"

void node_expand_radius(SceneNode *node, u32 distance, u32 *radius)
{
    Vector3 offset;
    u32 length, total, reach;

    for (; node; node = node->sibling) {
        offset.x = node->data->offset.x + node->translation.x;
        offset.y = node->data->offset.y + node->translation.y;
        offset.z = node->data->offset.z + node->translation.z;
        length = (offset.x || offset.y || offset.z) ? length_int3(&offset) : 0;
        total = distance + length;
        reach = total + node->data->radius;
        if (*radius < reach) {
            *radius = reach;
        }
        if (node->children) {
            node_expand_radius(node->children, total, radius);
        }
    }
}
