#include "room_inventory.h"
#include "game_dialogue.h"

void initialize_perspective(s32 fieldOfView, s32 aspect, s32 nearClip, s32 farClip,
                            s32 width, s32 height, s32 left, s32 top, void *view);
void resource_identity_matrix(Basis *matrix);

s32 build_inventory_carousel(RoomPad *current, RoomPad *previous)
{
    s32 i, count;
    s32 built = 0;
    InventoryModel *model;
    s32 offset;

    D_80094DC0 = 0;
    D_80094DD8 = 0;
    D_80094DD4 = 0;
    D_80094DC8 = 0;
    for (i = 0; i < D_800B3310; i++) {
        if ((D_800B595C[i] & 15) == ITEM_HELD) {
            D_80094DC8++;
        }
    }
    if (D_80094DC8) {
        D_80094DC4 = resource_allocate(sizeof(InventoryEntry) * D_80094DC8);
        if (D_80094DC4) {
            count = 0;
            for (i = 0; i < D_800B3310; i++) {
                if ((D_800B595C[i] & 15) == ITEM_HELD) {
                    D_80094DC4[count].id = i;
                    D_80094DC4[count].name = D_800BFB28[i];
                    model = create_inventory_model(D_80094DC4[count].name);
                    D_80094DC4[count].model = model;
                    if (model->actor.size) {
                        if ((u32)model->actor.size > 110) {
                            model->root->scale.x = 110u * 4096 / D_80094DC4[count].model->actor.size;
                            model->root->scale.y = 110u * 4096 / D_80094DC4[count].model->actor.size;
                            model->root->scale.z = 110u * 4096 / D_80094DC4[count].model->actor.size;
                        } else if ((u32)model->actor.size < 36) {
                            model->root->scale.x = 36u * 4096 / D_80094DC4[count].model->actor.size;
                            model->root->scale.y = 36u * 4096 / D_80094DC4[count].model->actor.size;
                            model->root->scale.z = 36u * 4096 / D_80094DC4[count].model->actor.size;
                        }
                    }
                    D_80094DC4[count].model->actor.hidden = 1;
                    count++;
                }
            }

            /* Center the equipped item, falling back to the last pickup. */
            for (i = 0; i < D_80094DC8; i++) {
                if (D_800C0BA4 == -1) {
                    if (D_800B3294 == D_80094DC4[i].id) {
                        D_80094DD4 = i;
                    }
                } else if (D_800C0BA4 == D_80094DC4[i].id) {
                    D_80094DD4 = i;
                }
            }
            for (i = 0; i < D_80094DC8; i++) {
                InventoryModel *entry = D_80094DC4[i].model;
                entry->actor.angles.x = 300;
                D_80094DC4[i].model->actor.position.y = 75;
                D_80094DC4[i].model->actor.position.z = -510;
                entry->root->position.z = 150;
                offset = i - D_80094DD4;
                if (offset >= -1 && offset <= 1) {
                    D_80094DC4[i].model->actor.angles.y = -(offset * 1024);
                    D_80094DC4[i].model->actor.hidden = 0;
                }
                D_80094DC4[i].model->actor.transformValid = 0;
            }
            built = 1;
        }
    }
    initialize_perspective(0x2AA, 0x1555, 200, 590, 480, 240, 0, 0, D_80094D00);
    resource_identity_matrix(&D_80094D80);
    return built;
}
