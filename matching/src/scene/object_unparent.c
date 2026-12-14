#include "scene_object.h"

void object_unparent(SceneObject *object)
{
    SceneObject *parent = object->parent;

    if (parent) {
        if (object->previousSibling) {
            if ((object->previousSibling->nextSibling = object->nextSibling) != NULL) {
                object->nextSibling->previousSibling = object->previousSibling;
            }
        } else {
            if ((parent->children = object->nextSibling) != NULL) {
                object->nextSibling->previousSibling = NULL;
            }
        }
        object->parent = NULL;
    }
}
