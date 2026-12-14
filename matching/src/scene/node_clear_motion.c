#include "common.h"
#include "scene_object.h"

void node_clear_motion(SceneNode *node)
{
    s32 i;
    TransformedSphere *sphere = node->spheres;
    TransformedBox *box;

    if (sphere) {
        for (i = 0; i < node->data->counts.byShape.sphereCount; i++, sphere++) {
            sphere->velocity.x = 0;
            sphere->velocity.y = 0;
            sphere->velocity.z = 0;
        }
    }
    box = node->boxes;
    if (box) {
        for (i = 0; i < node->data->counts.byShape.boxCount; i++, box++) {
            box->velocity.x = 0;
            box->velocity.y = 0;
            box->velocity.z = 0;
        }
    }
}
