#include "scene_object.h"

s32 object_count(s32 group)
{
    s32 count = 0;
    SceneObject *object;

    for (object = gActorGroups[group]; object; object = object->groupNext) {
        count++;
    }
    return count;
}
