#include "scene_object.h"
#include "scene_view.h"

void object_sort_list_a(void)
{
    SceneObject *first = (SceneObject *)gInventoryModelList;
    SceneObject *object;

    for (object = first; object; object = object->listNext) {
        object->sortNext = object->listNext;
    }
    object_sort_visible(first);
}
