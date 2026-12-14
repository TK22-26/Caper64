#include "scene_query.h"

s32 object_compare_positions(ObjectEntry *a, ObjectEntry *b)
{
    SceneObject *left = a->object;
    SceneObject *right = b->object;
    s32 x1 = left->position.x >> 15;
    s32 x2 = right->position.x >> 15;

    if (x1 > x2) {
        return 1;
    }
    if (x1 < x2) {
        return -1;
    }
    if (left->position.z > right->position.z) {
        return 1;
    }
    if (left->position.z < right->position.z) {
        return -1;
    }
    return 0;
}
