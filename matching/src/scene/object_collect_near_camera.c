#include "common.h"
#include "scene_query.h"
#include "scene_view.h"

void object_collect_near_camera(void)
{
    Vector3 forward, offset, center;
    SceneObject *nearby;

    forward.x = 0;
    forward.y = 0;
    forward.z = -gActiveViewport->farClip / 2;
    transform_q12(&gCameraBasis, &forward, &offset);
    center.x = offset.x + gViewBasis.row[3][0] / 4096;
    center.y = offset.y + gViewBasis.row[3][1] / 4096;
    center.z = offset.z + gViewBasis.row[3][2] / 4096;

    nearby = object_query_index(gRoomObjectIndex, &center, gActiveViewport->farClip / 2, NULL);
    nearby = object_query_list((SceneObject *)gRoomActorList[0], &center, gActiveViewport->farClip / 2,
                               nearby, 0);
    object_sort_visible(nearby);
}
