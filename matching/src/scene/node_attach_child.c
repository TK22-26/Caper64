#include "scene_object.h"

void node_attach_child(SceneObject *owner, SceneNode *parent, SceneNode *node)
{
    if (parent) {
        node->sibling = parent->children;
        parent->children = node;
    } else {
        node->sibling = owner->roots;
        owner->roots = node;
    }

    node->next = owner->nodes;
    if (node->next) {
        node->next->previous = node;
    }
    node->previous = NULL;
    owner->nodes = node;
    node->parent = parent;
    node->owner = owner;
}
