#include "common.h"
#include "scene_query.h"
#include "scene_view.h"

s32 object_sort_visible(SceneObject *object)
{
    SceneObject *next;
    s32 count = 0;
    Vector3 delta, view;

    for (; object; object = next) {
        next = object->sortNext;
        if (!object->hidden) {
            delta.x = object->position.x - D_800BB978.row[3][0] / 4096;
            delta.y = object->position.y - D_800BB978.row[3][1] / 4096;
            delta.z = object->position.z - D_800BB978.row[3][2] / 4096;
            transform_q12(&D_800BB978, &delta, &view);

            view.z = -view.z;
            view.z += object->radius;
            if (view.z > D_800C0DE8->nearClip) {
                s32 width = ((view.z * D_800C0DE8->tanX) >> 12) + object->radius;
                s32 height = ((view.z * D_800C0DE8->tanY) >> 12) + object->radius;
                if (view.x <= width && view.x >= -width && view.y <= height && view.y >= -height) {
                    view.z >>= 10;
                    if (view.z >= 48) {
                        view.z = 47;
                    }
                    object->sortNext = D_800B31B8[view.z];
                    D_800B31B8[view.z] = object;
                }
            }
        }
        count++;
    }
    return count;
}
