#include "common.h"
#include "catalog.h"

SceneNode **resource_create_nodes(ResourceCatalog *catalog, SceneObject *object,
                                  const char *name, SceneNode *root)
{
    s32 failed = 0;
    SceneNode **nodes = NULL;
    ModelTree *tree = resource_load_models(catalog, name);
    u32 i;

    if (tree) {
        nodes = resource_allocate_clear(tree->jointCount * sizeof(*nodes));
        if (nodes) {
            for (i = 0; !failed && i < tree->jointCount; i++) {
                s32 parent = tree->joints[i] >> 24;
                NodeData *data = (NodeData *)((u8 *)tree + (tree->joints[i] & MODEL_OFFSET));
                SceneNode *node = node_create(data);
                nodes[i] = node;
                if (node) {
                    if (root) {
                        if (parent < 0) {
                            node_attach_child(object, root, node);
                        } else {
                            node_attach_child(object, nodes[parent], node);
                        }
                    } else if (parent < 0) {
                        node_insert_sibling(object, NULL, node);
                    } else {
                        node_attach_child(object, nodes[parent], node);
                    }
                } else {
                    failed = 1;
                }
            }
            if (failed) {
                for (i = 0; i < tree->jointCount; i++) {
                    if (nodes[i]) {
                        node_detach(nodes[i]);
                        node_destroy(nodes[i]);
                    }
                }
                resource_deallocate(nodes);
                nodes = NULL;
            } else {
                /* All joints share the segment base stored in the last node. */
                for (i = 0; !failed && i < tree->jointCount; i++) {
                    nodes[i]->segment = &nodes[tree->jointCount - 1]->segmentBase;
                }
            }
        }
    }
    return nodes;
}
