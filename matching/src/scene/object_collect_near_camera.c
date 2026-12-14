#include "common.h"
#include "scene_query.h"
#include "scene_view.h"

void object_collect_near_camera(void)
{
    Vector3 forward, offset, center;
    SceneObject *nearby;

    forward.x = 0;
    forward.y = 0;
    forward.z = -D_800C0DE8->farClip / 2;
    transform_q12(&D_800C0960, &forward, &offset);
    center.x = offset.x + D_800BB978.row[3][0] / 4096;
    center.y = offset.y + D_800BB978.row[3][1] / 4096;
    center.z = offset.z + D_800BB978.row[3][2] / 4096;

    nearby = object_query_index(D_800B2FF0, &center, D_800C0DE8->farClip / 2, NULL);
    nearby = object_query_list((SceneObject *)D_800BBB18[0], &center, D_800C0DE8->farClip / 2,
                               nearby, 0);
    object_sort_visible(nearby);
}
