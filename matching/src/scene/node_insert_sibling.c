#include "scene_object.h"

void node_insert_sibling(SceneObject *owner, SceneNode *after, SceneNode *node)
{
    if (after) {
        node->sibling = after->sibling;
        node->parent = after->parent;
        after->sibling = node;
    } else {
        node->sibling = owner->roots;
        node->parent = NULL;
        owner->roots = node;
    }

    node->next = owner->nodes;
    if (node->next) {
        node->next->previous = node;
    }
    node->previous = NULL;
    owner->nodes = node;
    node->owner = owner;
}
