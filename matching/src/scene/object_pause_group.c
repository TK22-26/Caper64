#include "scene_object.h"

void object_pause_group(SceneObject *except, s32 group)
{
    SceneObject *object;

    for (object = D_800BBA70[group]; object; object = object->groupNext) {
        if (object != except) {
            object->paused = 1;
        }
    }
}
