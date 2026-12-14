#include "common.h"
#include "scene_object.h"

extern u32 gObjectCreationSerial;

void *object_create(SceneObject **list, s32 type, SceneUpdate update, SceneContact contact,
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
        object->motionReady = 0;
        object->roots = NULL;
        object->nodes = NULL;
        object->brightness = 4096;
        object->creationSerial = gObjectCreationSerial++;

        object->listPrevious = NULL;
        object->list = list;
        if ((object->listNext = *list) != NULL) {
            (*list)->listPrevious = object;
        }
        *list = object;
        object->groupPrevious = NULL;
        if ((object->groupNext = gActorGroups[type]) != NULL) {
            gActorGroups[type]->groupPrevious = object;
        }
        gActorGroups[type] = object;
        object->parent = NULL;
        object->previousSibling = NULL;
        object->nextSibling = NULL;
        object->children = NULL;
        object->updatePrevious = NULL;
        object->update = update;
        if (update) {
            object->updateNext = gObjectUpdateHead;
            if (gObjectUpdateHead) {
                gObjectUpdateHead->updatePrevious = object;
            }
            gObjectUpdateHead = object;
        } else {
            object->updateNext = NULL;
        }
        object->contact = contact;
        object->release = release;
        object->moveTo = moveTo;
        object->watchers = NULL;
        return object;
    }
    return NULL;
}
