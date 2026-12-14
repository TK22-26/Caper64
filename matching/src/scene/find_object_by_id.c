#include "scene_object.h"

SceneObject *find_object_by_id(s32 group, s32 id)
{
    SceneObject *object = D_800BBA70[group];
    s32 found = 0;
    SceneObject *result = NULL;

    while ((!found) & (object != NULL)) {
        if (object->id == id) {
            found = 1;
            result = object;
        }
        object = object->groupNext;
    }
    return result;
}
