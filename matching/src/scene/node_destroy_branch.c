#include "scene_object.h"

void node_destroy_branch(SceneNode *node)
{
    if (node->children) {
        node_destroy_siblings(node->children);
    }
    node_detach(node);
    node_destroy(node);
}
