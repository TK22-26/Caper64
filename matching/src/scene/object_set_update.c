#include "common.h"
#include "scene_object.h"

void object_set_update(SceneObject *object, SceneUpdate update)
{
    if (object->update) {
        object->update = update;
        if (gObjectUpdateWatch.target == object) {
            object_watch(object->updateNext, &gObjectUpdateWatch);
        }
        if (object->updatePrevious) {
            if ((object->updatePrevious->updateNext = object->updateNext) != NULL) {
                object->updateNext->updatePrevious = object->updatePrevious;
            }
        } else if ((gObjectUpdateHead = object->updateNext) != NULL) {
            object->updateNext->updatePrevious = NULL;
        }
    }
    object->update = update;
    if (update) {
        object->updatePrevious = NULL;
        object->updateNext = gObjectUpdateHead;
        if (gObjectUpdateHead) {
            gObjectUpdateHead->updatePrevious = object;
        }
        gObjectUpdateHead = object;
    }
}
