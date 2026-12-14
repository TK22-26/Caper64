#include "room_inventory.h"

extern s32 D_800BFE18;

void spin_selected_item(ItemPreview *preview)
{
    RoomModel *model;

    if (preview->actor.suspended) {
        return;
    }
    preview->actor.transformValid = 0;
    preview->actor.angles.y -= 32;
    if (preview->item == D_800C0BA4) {
        return;
    }
    preview->item = D_800C0BA4;
    object_clear_nodes(&preview->actor);
    if (D_800C0BA4 == -1) {
        return;
    }
    model = resource_load_models(D_800C0D88, D_800BFB28[D_800C0BA4]);
    if (model && resource_populate_nodes(D_800C0D88, &preview->actor, model, preview->joints, NULL)) {
        preview->actor.position.y = (-preview->actor.position.z * 60) / D_800BFE18;
        preview->actor.transformValid = 0;
        preview->actor.scale.x = 4096;
        preview->actor.scale.y = 4096;
        preview->actor.scale.z = 4096;
        object_compute_radius(&preview->actor);

        if ((u32)preview->actor.size > 110) {
            preview->actor.scale.x = (110u * 4096 / preview->actor.size) >> 3;
            preview->actor.scale.y = (110u * 4096 / preview->actor.size) >> 3;
            preview->actor.scale.z = (110u * 4096 / preview->actor.size) >> 3;
        } else if ((u32)preview->actor.size < 36) {
            preview->actor.scale.x = (36u * 4096 / preview->actor.size) >> 3;
            preview->actor.scale.y = (36u * 4096 / preview->actor.size) >> 3;
            preview->actor.scale.z = (36u * 4096 / preview->actor.size) >> 3;
        } else {
            preview->actor.scale.x = 512;
            preview->actor.scale.y = 512;
            preview->actor.scale.z = 512;
        }
    }
}
