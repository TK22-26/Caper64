#include "common.h"
#include "scene_object.h"

void object_update_all(void)
{
    SceneObject *current = gObjectUpdateHead;

    gObjectUpdateWatch.notify = object_watch_successor;
    while ((!gStopObjectUpdates) & (current != NULL)) {
        object_watch(current->updateNext, &gObjectUpdateWatch);
        if (!current->paused) {
            current->update(current);
        }
        current = gObjectUpdateWatch.target;
        object_unwatch(&gObjectUpdateWatch);
    }
}
