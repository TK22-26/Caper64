#include "scene_object.h"

void object_sort_list_a(void)
{
    SceneObject *first = (SceneObject *)D_800BB09C;
    SceneObject *object;

    for (object = first; object; object = object->listNext) {
        object->sortNext = object->listNext;
    }
    object_sort_visible(first);
}
