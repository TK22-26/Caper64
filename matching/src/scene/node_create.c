#include "common.h"
#include "scene_object.h"

void resource_copy_bytes(const void *source, void *destination, u32 size);

SceneNode *node_create(NodeData *data)
{
    SceneNode *node = resource_allocate(sizeof(SceneNode));

    if (node) {
        node->owner = NULL;
        node->parent = NULL;
        node->sibling = NULL;
        node->children = NULL;
        node->previous = NULL;
        node->next = NULL;
        node->translation.x = 0;
        node->translation.y = 0;
        node->translation.z = 0;
        node->rotation.x = 0;
        node->rotation.y = 0;
        node->rotation.z = 0;
        node->scale.x = 4096;
        node->scale.y = 4096;
        node->scale.z = 4096;
        node->data = data;
        node->flags = data->flags;
        node->spheres = NULL;
        node->boxes = NULL;
        node->buffer = NULL;
        if (node->flags & 8) {
            node->buffer = resource_allocate(node->data->segmentCount * sizeof(void *));
            if (node->buffer) {
                resource_copy_bytes(node->data->segments, node->buffer,
                                    node->data->segmentCount * sizeof(void *));
            }
        }
        return node;
    }
    return NULL;
}
