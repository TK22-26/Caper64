#include "scene_object.h"

void object_destroy_all(SceneObject **head)
{
    while (*head) {
        object_destroy(*head);
    }
}
