#include "scene_object.h"

void object_unwatch(ObjectWatch *watch)
{
    SceneObject *target = watch->target;

    if (target) {
        if (watch->next) {
            if ((watch->next->previous = watch->previous) != NULL) {
                watch->previous->next = watch->next;
            }
        } else {
            if ((target->watchers = watch->previous) != NULL) {
                watch->previous->next = NULL;
            }
        }
        watch->target = NULL;
    }
}
