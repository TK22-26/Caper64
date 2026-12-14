#include "common.h"
#include "scene_object.h"

void object_set_group(SceneObject *object, s32 type)
{
    if (object->groupPrevious) {
        if ((object->groupPrevious->groupNext = object->groupNext) != NULL) {
            object->groupNext->groupPrevious = object->groupPrevious;
        }
    } else if ((D_800BBA70[object->type] = object->groupNext) != NULL) {
        object->groupNext->groupPrevious = NULL;
    }
    object->groupPrevious = NULL;
    if ((object->groupNext = D_800BBA70[type]) != NULL) {
        D_800BBA70[type]->groupPrevious = object;
    }
    D_800BBA70[type] = object;
    object->type = type;
}
