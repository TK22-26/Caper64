#include "common.h"
#include "scene_object.h"

void object_set_group(SceneObject *object, s32 type)
{
    if (object->groupPrevious) {
        if ((object->groupPrevious->groupNext = object->groupNext) != NULL) {
            object->groupNext->groupPrevious = object->groupPrevious;
        }
    } else if ((gActorGroups[object->type] = object->groupNext) != NULL) {
        object->groupNext->groupPrevious = NULL;
    }
    object->groupPrevious = NULL;
    if ((object->groupNext = gActorGroups[type]) != NULL) {
        gActorGroups[type]->groupPrevious = object;
    }
    gActorGroups[type] = object;
    object->type = type;
}
