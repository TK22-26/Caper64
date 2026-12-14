#include "common.h"
#include "scene_object.h"

void node_build_transforms(SceneNode *node, Basis *parent, Basis *parentScale)
{
    SceneNode *first = node;
    Vector3 offset;
    Basis localScale;

    /* Process each sibling list in three passes. The children share the
     * scale matrix produced at the end of the first pass. */
    for (node = first; node; node = node->sibling) {
        diagonal_scale_basis(&node->scale, &localScale);
        scaled_rotation_q12(&node->rotation, &node->scale, &node->transform);
    }
    for (node = first; node; node = node->sibling) {
        if (!(node->flags & 7)) {
            multiply_basis_q12(parent, &node->transform, &node->transform);
        } else {
            multiply_basis_q12(&node->transform, parentScale, &node->transform);
        }
        offset.x = node->data->offset.x + node->translation.x;
        offset.y = node->data->offset.y + node->translation.y;
        offset.z = node->data->offset.z + node->translation.z;
        transform_unscaled(parent, &offset, (Vector3 *)node->transform.row[3]);
        node->transform.row[3][0] += parent->row[3][0];
        node->transform.row[3][1] += parent->row[3][1];
        node->transform.row[3][2] += parent->row[3][2];
        pack_basis(&node->transform, node->packed);
    }
    for (node = first; node; node = node->sibling) {
        if (node->children) {
            node_build_transforms(node->children, &node->transform, &localScale);
        }
    }
}
