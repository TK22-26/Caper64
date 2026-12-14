#include "scene_object.h"

void object_watch(SceneObject *object, ObjectWatch *watch)
{
    watch->target = object;
    if (object) {
        watch->previous = object->watchers;
        if (watch->previous) {
            object->watchers->next = watch;
        }
        object->watchers = watch;
        watch->next = NULL;
    }
}
