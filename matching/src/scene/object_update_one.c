#include "scene_object.h"

extern ObjectWatch D_80095BE8;

void object_update_one(SceneObject *object)
{
    D_80095BE8.notify = object_watch_successor;
    if (object) {
        object_watch(object->next, &D_80095BE8);
        if (!object->paused) {
            object->update(object);
        }
        object_unwatch(&D_80095BE8);
    }
}
