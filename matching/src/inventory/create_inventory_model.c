#include "room_inventory.h"

extern const char D_80093530[];

InventoryModel *create_inventory_model(const char *name)
{
    InventoryModel *item = NULL;
    RoomModel *model = resource_load_models(D_800C0D88, name);

    if (!model) {
        model = resource_load_models(D_800C0D88, D_80093530);
    }
    if (model) {
        item = object_create(&D_800BB09C, 1, NULL, NULL, NULL, NULL,
                             (model->jointCount + 1) * sizeof(void *));
        if (item) {
            if (resource_populate_nodes(D_800C0D88, &item->actor,
                                        resource_load_models(D_800C0D88, D_80093530),
                                        &item->root, NULL)) {
                if (resource_populate_nodes(D_800C0D88, &item->actor, model, item->joints, item->root)) {
                    object_compute_radius(&item->actor);
                } else {
                    object_destroy(item);
                    item = NULL;
                }
            }
        }
    }
    return item;
}
