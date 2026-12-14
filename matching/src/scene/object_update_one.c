#include "scene_object.h"

extern ObjectWatch gObjectUpdateWatch;

void object_update_one(SceneObject *object)
{
    gObjectUpdateWatch.notify = object_watch_successor;
    if (object) {
        object_watch(object->updateNext, &gObjectUpdateWatch);
        if (!object->paused) {
            object->update(object);
        }
        object_unwatch(&gObjectUpdateWatch);
    }
}
