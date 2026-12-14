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
            delta.x = object->position.x - gViewBasis.row[3][0] / 4096;
            delta.y = object->position.y - gViewBasis.row[3][1] / 4096;
            delta.z = object->position.z - gViewBasis.row[3][2] / 4096;
            transform_q12(&gViewBasis, &delta, &view);

            view.z = -view.z;
            view.z += object->radius;
            if (view.z > gActiveViewport->nearClip) {
                s32 width = ((view.z * gActiveViewport->tanX) >> 12) + object->radius;
                s32 height = ((view.z * gActiveViewport->tanY) >> 12) + object->radius;
                if (view.x <= width && view.x >= -width && view.y <= height && view.y >= -height) {
                    view.z >>= 10;
                    if (view.z >= 48) {
                        view.z = 47;
                    }
                    object->sortNext = gObjectDepthBuckets[view.z];
                    gObjectDepthBuckets[view.z] = object;
                }
            }
        }
        count++;
    }
    return count;
}
