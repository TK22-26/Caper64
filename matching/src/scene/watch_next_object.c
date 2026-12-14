#include "scene_object.h"

void watch_next_object(SceneObject *self, ObjectWatch *watch)
{
    object_watch(self->groupNext, watch);
}
