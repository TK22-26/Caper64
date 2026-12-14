#include "common.h"
#include "scene_object.h"

void object_destroy(SceneObject *object)
{
    ObjectWatch *watch;
    SceneObject *child;

    /* A callback may install a new watcher or advance the update cursor. */
    while ((watch = object->watchers) != NULL) {
        if ((object->watchers = watch->previous) != NULL) {
            object->watchers->next = NULL;
        }
        watch->target = NULL;
        if (watch->notify) {
            watch->notify(object, watch);
        }
    }
    if (object->release) {
        object->release(object);
    }

    if (object->listPrevious) {
        if ((object->listPrevious->listNext = object->listNext) != NULL) {
            object->listNext->listPrevious = object->listPrevious;
        }
    } else if ((*object->list = object->listNext) != NULL) {
        object->listNext->listPrevious = NULL;
    }
    if (object->groupPrevious) {
        if ((object->groupPrevious->groupNext = object->groupNext) != NULL) {
            object->groupNext->groupPrevious = object->groupPrevious;
        }
    } else if ((D_800BBA70[object->type] = object->groupNext) != NULL) {
        object->groupNext->groupPrevious = NULL;
    }

    if (object->parent) {
        if (object->previousSibling) {
            if ((object->previousSibling->nextSibling = object->nextSibling) != NULL) {
                object->nextSibling->previousSibling = object->previousSibling;
            }
        } else if ((object->parent->children = object->nextSibling) != NULL) {
            object->nextSibling->previousSibling = NULL;
        }
    }
    child = object->children;
    while (child) {
        SceneObject *next = child->nextSibling;

        child->parent = NULL;
        child->previousSibling = NULL;
        child->nextSibling = NULL;
        child = next;
    }

    if (object->update) {
        if (object->previous) {
            if ((object->previous->next = object->next) != NULL) {
                object->next->previous = object->previous;
            }
        } else if ((D_800BAFE4 = object->next) != NULL) {
            object->next->previous = NULL;
        }
    }
    object_clear_nodes(object);
    resource_deallocate(object);
}
