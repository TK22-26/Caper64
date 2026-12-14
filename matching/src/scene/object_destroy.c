#include "common.h"
#include "scene_object.h"

void object_destroy(void *instance)
{
    SceneObject *object = instance;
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
    } else if ((gActorGroups[object->type] = object->groupNext) != NULL) {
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
        if (object->updatePrevious) {
            if ((object->updatePrevious->updateNext = object->updateNext) != NULL) {
                object->updateNext->updatePrevious = object->updatePrevious;
            }
        } else if ((gObjectUpdateHead = object->updateNext) != NULL) {
            object->updateNext->updatePrevious = NULL;
        }
    }
    object_clear_nodes(object);
    resource_deallocate(object);
}
