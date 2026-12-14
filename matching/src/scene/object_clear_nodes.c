#include "scene_object.h"

void object_clear_nodes(SceneObject *object)
{
    SceneNode *node = object->nodes;

    while (node) {
        SceneNode *next = node->next;
        node_destroy(node);
        node = next;
    }
    object->roots = NULL;
    object->nodes = NULL;
}
