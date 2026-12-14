#include "common.h"
#include "catalog.h"

#define FIX_MODEL_LIST(slot) \
    if (node->display[slot]) { \
        node->display[slot] = (ModelList *)((u32)node->display[slot] + (u32)node); \
        resource_relocate_display_list(catalog, node, node->display[slot]->commands); \
    }

s32 resource_relocate_models(ResourceCatalog *catalog, ModelTree *tree)
{
    s32 failed = 0;
    u32 i, j;

    for (i = 0; !failed && i < tree->jointCount; i++) {
        NodeData *node = (NodeData *)((u8 *)tree + (tree->joints[i] & MODEL_OFFSET));

        FIX_MODEL_LIST(0);
        FIX_MODEL_LIST(1);
        FIX_MODEL_LIST(2);
        FIX_MODEL_LIST(3);
        node->spheres = (SphereEnclosure *)((u32)node->spheres + (u32)node);
        node->boxes = (BoxEnclosure *)((u32)node->boxes + (u32)node);
        if (node->flags & 8) {
            for (j = 0; !failed && j < node->segmentCount; j++) {
                ResourceRecord *entry = (ResourceRecord *)((u8 *)catalog->secondaryRecords +
                                                           (u32)node->segments[j]);
                node->segments[j] = resource_load_secondary_record(catalog, entry);
                if (!node->segments[j]) {
                    failed = 1;
                }
            }
        }
    }
    return !failed;
}
