#include "scene_object.h"

void object_set_parent(SceneObject *parent, SceneObject *child)
{
    object_unparent(child);
    child->parent = parent;
    child->nextSibling = parent->children;
    if (child->nextSibling) {
        child->nextSibling->previousSibling = child;
    }
    child->previousSibling = NULL;
    parent->children = child;
}
