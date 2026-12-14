#include "scene_object.h"

void object_resume_all(void)
{
    SceneObject *object;

    for (object = D_800BAFE4; object; object = object->next) {
        object->paused = 0;
    }
}
