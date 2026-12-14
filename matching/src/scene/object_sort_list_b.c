#include "scene_object.h"

void object_sort_list_b(void)
{
    SceneObject *first = (SceneObject *)D_800BB038[0];
    SceneObject *object;

    for (object = first; object; object = object->listNext) {
        object->sortNext = object->listNext;
    }
    object_sort_visible(first);
}
