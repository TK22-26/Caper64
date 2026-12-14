#include "common.h"
#include "scene_object.h"

void object_set_update(SceneObject *object, SceneUpdate update)
{
    if (object->update) {
        object->update = update;
        if (D_80095BE8.target == object) {
            object_watch(object->next, &D_80095BE8);
        }
        if (object->previous) {
            if ((object->previous->next = object->next) != NULL) {
                object->next->previous = object->previous;
            }
        } else if ((D_800BAFE4 = object->next) != NULL) {
            object->next->previous = NULL;
        }
    }
    object->update = update;
    if (update) {
        object->previous = NULL;
        object->next = D_800BAFE4;
        if (D_800BAFE4) {
            D_800BAFE4->previous = object;
        }
        D_800BAFE4 = object;
    }
}
