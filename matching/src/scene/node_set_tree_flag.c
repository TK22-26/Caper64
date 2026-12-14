#include "scene_object.h"

void node_set_tree_flag(SceneNode *node, s32 enabled)
{
    SceneNode *child;

    if (enabled) {
        node->flags |= 0x10;
    } else {
        node->flags &= ~0x10;
    }
    for (child = node->children; child; child = child->sibling) {
        node_set_tree_flag(child, enabled);
    }
}
