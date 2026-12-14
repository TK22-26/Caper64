#include "common.h"
#include "scene_object.h"

extern u32 D_80095BE0;

SceneObject *object_create(SceneObject **list, s32 type, SceneUpdate update, SceneContact contact,
                           SceneUpdate release, ScenePosition moveTo, u32 extraBytes)
{
    SceneObject *object = resource_allocate(sizeof(SceneObject) + extraBytes);

    if (object) {
        object->type = type;
        object->id = 0;
        object->position.x = 0;
        object->position.y = 0;
        object->position.z = 0;
        object->velocity.x = 0;
        object->velocity.y = 0;
        object->velocity.z = 0;
        object->angles.x = 0;
        object->angles.y = 0;
        object->angles.z = 0;
        object->scale.x = 4096;
        object->scale.y = 4096;
        object->scale.z = 4096;
        object->paused = 0;
        object->radius = 0;
        object->hidden = 0;
        object->transformsReady = 0;
        object->moving = 0;
        object->roots = NULL;
        object->nodes = NULL;
        object->brightness = 4096;
        object->attributes = D_80095BE0++;

        object->listPrevious = NULL;
        object->list = list;
        if ((object->listNext = *list) != NULL) {
            (*list)->listPrevious = object;
        }
        *list = object;
        object->groupPrevious = NULL;
        if ((object->groupNext = D_800BBA70[type]) != NULL) {
            D_800BBA70[type]->groupPrevious = object;
        }
        D_800BBA70[type] = object;
        object->parent = NULL;
        object->previousSibling = NULL;
        object->nextSibling = NULL;
        object->children = NULL;
        object->previous = NULL;
        object->update = update;
        if (update) {
            object->next = D_800BAFE4;
            if (D_800BAFE4) {
                D_800BAFE4->previous = object;
            }
            D_800BAFE4 = object;
        } else {
            object->next = NULL;
        }
        object->contact = contact;
        object->release = release;
        object->moveTo = moveTo;
        object->watchers = NULL;
        return object;
    }
    return NULL;
}
