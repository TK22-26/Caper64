#include "scene_object.h"

void object_resume_all(void)
{
    SceneObject *object;

    for (object = gObjectUpdateHead; object; object = object->updateNext) {
        object->paused = 0;
    }
}
