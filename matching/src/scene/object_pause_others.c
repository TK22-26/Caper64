#include "scene_object.h"

void object_pause_others(SceneObject *except)
{
    SceneObject *object;

    for (object = gObjectUpdateHead; object; object = object->updateNext) {
        if (object != except) {
            object->paused = 1;
        }
    }
}
