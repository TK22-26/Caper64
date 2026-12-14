#include "common.h"
#include "scene_object.h"

void object_update_all(void)
{
    SceneObject *current = D_800BAFE4;

    D_80095BE8.notify = object_watch_successor;
    while ((!D_800BFDA8) & (current != NULL)) {
        object_watch(current->next, &D_80095BE8);
        if (!current->paused) {
            current->update(current);
        }
        current = D_80095BE8.target;
        object_unwatch(&D_80095BE8);
    }
}
