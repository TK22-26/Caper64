#include "room_inventory.h"

extern s32 gOverlayFocalY;

void spin_selected_item(ItemPreview *preview)
{
    RoomModel *model;

    if (preview->actor.parent) {
        return;
    }
    preview->actor.transformsReady = 0;
    preview->actor.angles.y -= 32;
    if (preview->item == gSelectedItemId) {
        return;
    }
    preview->item = gSelectedItemId;
    object_clear_nodes(&preview->actor);
    if (gSelectedItemId == -1) {
        return;
    }
    model = resource_load_models(gResourceCatalog, gInventoryItemNames[gSelectedItemId]);
    if (model && resource_populate_nodes(gResourceCatalog, &preview->actor, model, preview->joints, NULL)) {
        preview->actor.position.y = (-preview->actor.position.z * 60) / gOverlayFocalY;
        preview->actor.transformsReady = 0;
        preview->actor.scale.x = 4096;
        preview->actor.scale.y = 4096;
        preview->actor.scale.z = 4096;
        object_compute_radius(&preview->actor);

        if ((u32)preview->actor.radius > 110) {
            preview->actor.scale.x = (110u * 4096 / preview->actor.radius) >> 3;
            preview->actor.scale.y = (110u * 4096 / preview->actor.radius) >> 3;
            preview->actor.scale.z = (110u * 4096 / preview->actor.radius) >> 3;
        } else if ((u32)preview->actor.radius < 36) {
            preview->actor.scale.x = (36u * 4096 / preview->actor.radius) >> 3;
            preview->actor.scale.y = (36u * 4096 / preview->actor.radius) >> 3;
            preview->actor.scale.z = (36u * 4096 / preview->actor.radius) >> 3;
        } else {
            preview->actor.scale.x = 512;
            preview->actor.scale.y = 512;
            preview->actor.scale.z = 512;
        }
    }
}
