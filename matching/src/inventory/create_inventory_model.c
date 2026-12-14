#include "room_inventory.h"

extern const char gEmptyItemModelKey[];

InventoryModel *create_inventory_model(const char *name)
{
    InventoryModel *item = NULL;
    RoomModel *model = resource_load_models(gResourceCatalog, name);

    if (!model) {
        model = resource_load_models(gResourceCatalog, gEmptyItemModelKey);
    }
    if (model) {
        item = object_create(&gInventoryModelList, 1, NULL, NULL, NULL, NULL,
                             (model->jointCount + 1) * sizeof(void *));
        if (item) {
            if (resource_populate_nodes(gResourceCatalog, &item->actor,
                                        resource_load_models(gResourceCatalog, gEmptyItemModelKey),
                                        &item->root, NULL)) {
                if (resource_populate_nodes(gResourceCatalog, &item->actor, model, item->joints, item->root)) {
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
