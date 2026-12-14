#include "common.h"
#include "scene_object.h"

void node_update_motion(SceneNode *node)
{
    TransformedSphere *sphere;
    TransformedBox *box;
    SphereEnclosure *source;
    BoxEnclosure *bounds;
    s32 i;

    /* Spheres store integer centers and Q12 changes. */
    sphere = node->spheres;
    if (sphere) {
        source = node->data->spheres;
        for (i = 0; i < node->data->counts.byShape.sphereCount; source++, i++, sphere++) {
            sphere->velocity = sphere->center;
            transform_q12(&node->transform, &source->center, &sphere->center);
            sphere->center.x += node->transform.row[3][0] / 4096;
            sphere->center.y += node->transform.row[3][1] / 4096;
            sphere->center.z += node->transform.row[3][2] / 4096;
            sphere->velocity.x = (sphere->center.x - sphere->velocity.x) << 12;
            sphere->velocity.y = (sphere->center.y - sphere->velocity.y) << 12;
            sphere->velocity.z = (sphere->center.z - sphere->velocity.z) << 12;
        }
    }

    /* Boxes keep both the old and new translations in Q12. */
    box = node->boxes;
    if (box) {
        bounds = node->data->boxes;
        for (i = 0; i < node->data->counts.byShape.boxCount; i++, box++, bounds++) {
            box->velocity.x = box->transform.row[3][0];
            box->velocity.y = box->transform.row[3][1];
            box->velocity.z = box->transform.row[3][2];
            transform_unscaled(&node->transform, &bounds->center, (Vector3 *)box->transform.row[3]);
            box->transform.row[3][0] += node->transform.row[3][0];
            box->transform.row[3][1] += node->transform.row[3][1];
            box->transform.row[3][2] += node->transform.row[3][2];
            multiply_basis_q12(&node->transform, &bounds->axes, &box->transform);
            box->velocity.x = box->transform.row[3][0] - box->velocity.x;
            box->velocity.y = box->transform.row[3][1] - box->velocity.y;
            box->velocity.z = box->transform.row[3][2] - box->velocity.z;
        }
    }
}
