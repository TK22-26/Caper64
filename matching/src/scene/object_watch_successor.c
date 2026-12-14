#include "scene_object.h"

void object_watch_successor(SceneObject *self, ObjectWatch *watch)
{
    object_watch(self->updateNext, watch);
}
