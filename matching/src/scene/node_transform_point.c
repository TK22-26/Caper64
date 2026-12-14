#include "common.h"
#include "scene_object.h"

void node_transform_point(SceneNode *node, Vector3 *point, Vector3 *dest)
{
    if (!node->owner->transformsReady) {
        object_build_transforms(node->owner);
    }
    transform_wide_q12(&node->transform, point, dest);
    dest->x += node->transform.row[3][0] / 4096;
    dest->y += node->transform.row[3][1] / 4096;
    dest->z += node->transform.row[3][2] / 4096;
}
