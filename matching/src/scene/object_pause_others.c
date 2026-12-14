#include "scene_object.h"

void object_pause_others(SceneObject *except)
{
    SceneObject *object;

    for (object = D_800BAFE4; object; object = object->next) {
        if (object != except) {
            object->paused = 1;
        }
    }
}
