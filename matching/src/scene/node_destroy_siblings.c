#include "scene_object.h"

void node_destroy_siblings(SceneNode *node)
{
    SceneNode *next;

    if (node->children) {
        node_destroy_siblings(node->children);
    }

    while (node) {
        next = node->sibling;
        node_detach(node);
        node_destroy(node);
        node = next;
    }
}
