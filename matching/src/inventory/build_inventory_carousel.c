#include "room_inventory.h"
#include "game_dialogue.h"
#include "scene_view.h"

s32 build_inventory_carousel(RoomPad *current, RoomPad *previous)
{
    s32 i, count;
    s32 built = 0;
    InventoryModel *model;
    s32 offset;

    gInventoryCloseRequested = 0;
    gInventoryTurning = 0;
    gCarouselIndex = 0;
    gCarouselCount = 0;
    for (i = 0; i < gInventoryCount; i++) {
        if ((gInventoryFlags[i] & 15) == ITEM_HELD) {
            gCarouselCount++;
        }
    }
    if (gCarouselCount) {
        gCarouselEntries = resource_allocate(sizeof(InventoryEntry) * gCarouselCount);
        if (gCarouselEntries) {
            count = 0;
            for (i = 0; i < gInventoryCount; i++) {
                if ((gInventoryFlags[i] & 15) == ITEM_HELD) {
                    gCarouselEntries[count].id = i;
                    gCarouselEntries[count].name = gInventoryItemNames[i];
                    model = create_inventory_model(gCarouselEntries[count].name);
                    gCarouselEntries[count].model = model;
                    if (model->actor.radius) {
                        if ((u32)model->actor.radius > 110) {
                            model->root->scale.x = 110u * 4096 / gCarouselEntries[count].model->actor.radius;
                            model->root->scale.y = 110u * 4096 / gCarouselEntries[count].model->actor.radius;
                            model->root->scale.z = 110u * 4096 / gCarouselEntries[count].model->actor.radius;
                        } else if ((u32)model->actor.radius < 36) {
                            model->root->scale.x = 36u * 4096 / gCarouselEntries[count].model->actor.radius;
                            model->root->scale.y = 36u * 4096 / gCarouselEntries[count].model->actor.radius;
                            model->root->scale.z = 36u * 4096 / gCarouselEntries[count].model->actor.radius;
                        }
                    }
                    gCarouselEntries[count].model->actor.hidden = 1;
                    count++;
                }
            }

            /* Center the equipped item, falling back to the last pickup. */
            for (i = 0; i < gCarouselCount; i++) {
                if (gSelectedItemId == -1) {
                    if (gLastAcquiredItemId == gCarouselEntries[i].id) {
                        gCarouselIndex = i;
                    }
                } else if (gSelectedItemId == gCarouselEntries[i].id) {
                    gCarouselIndex = i;
                }
            }
            for (i = 0; i < gCarouselCount; i++) {
                InventoryModel *entry = gCarouselEntries[i].model;
                entry->actor.angles.x = 300;
                gCarouselEntries[i].model->actor.position.y = 75;
                gCarouselEntries[i].model->actor.position.z = -510;
                entry->root->translation.z = 150;
                offset = i - gCarouselIndex;
                if (offset >= -1 && offset <= 1) {
                    gCarouselEntries[i].model->actor.angles.y = -(offset * 1024);
                    gCarouselEntries[i].model->actor.hidden = 0;
                }
                gCarouselEntries[i].model->actor.transformsReady = 0;
            }
            built = 1;
        }
    }
    initialize_perspective(0x2AA, 0x1555, 200, 590, 480, 240, 0, 0, gInventoryViewport);
    resource_identity_matrix(&gInventoryViewMatrix);
    return built;
}
