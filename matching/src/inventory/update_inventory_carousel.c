#include "room_inventory.h"
#include "game_dialogue.h"

enum {
    INVENTORY_R = 0x10, INVENTORY_RIGHT = 0x100, INVENTORY_LEFT = 0x200,
    INVENTORY_Z = 0x2000, INVENTORY_B = 0x4000, INVENTORY_A = 0x8000
};

#define PRESSED(button) ((current->buttons & (button)) && !(previous->buttons & (button)))
#define ITEM_AT(offset) (gCarouselEntries[gCarouselIndex + (offset)].model->actor)

void update_inventory_carousel(RoomPad *current, RoomPad *previous)
{
    s32 i;

    object_update_one(gItemPreview);
    if (PRESSED(INVENTORY_Z) || PRESSED(INVENTORY_R)) {
        gInventoryCloseRequested = 1;
        play_sound_effect(NULL, 210, 0, 4096);
    } else if (!gInventoryTurning) {
        if (gCarouselCount && PRESSED(INVENTORY_A)) {
            if (gSelectedItemId == -1) {
                gSelectedItemId = gCarouselEntries[gCarouselIndex].id;
                play_sound_effect(NULL, 209, 0, 4096);
            } else if (gSelectedItemId != gCarouselEntries[gCarouselIndex].id) {
                gSelectedItemId = gCarouselEntries[gCarouselIndex].id;
                play_sound_effect(NULL, 209, 0, 4096);
            } else {
                gSelectedItemId = -1;
                play_sound_effect(NULL, 210, 0, 4096);
            }
        } else if (PRESSED(INVENTORY_B)) {
            gInventoryCloseRequested = 1;
            play_sound_effect(NULL, 210, 0, 4096);
        } else if (gCarouselCount && ((current->x < -40 && previous->x > -40) ||
                                   PRESSED(INVENTORY_LEFT))) {
            if (gCarouselIndex > 0) {
                play_sound_effect(NULL, 209, 0, 4096);
                gInventoryTurnStep = -128;
                gInventoryTurnFramesLeft = 8;
                gInventoryTurning = 1;
                ITEM_AT(0).hidden = 0;
                ITEM_AT(0).transformsReady = 0;
                if (gCarouselIndex - 2 >= 0) {
                    ITEM_AT(-2).hidden = 0;
                    ITEM_AT(-2).angles.y = 2048;
                    ITEM_AT(-2).transformsReady = 0;
                }
                gCarouselIndex--;
            }
        } else if (gCarouselCount && ((current->x > 40 && previous->x < 40) ||
                                   PRESSED(INVENTORY_RIGHT))) {
            if (gCarouselIndex < gCarouselCount - 1) {
                play_sound_effect(NULL, 209, 0, 4096);
                gInventoryTurnStep = 128;
                gInventoryTurnFramesLeft = 8;
                gInventoryTurning = 1;
                ITEM_AT(0).hidden = 0;
                ITEM_AT(0).transformsReady = 0;
                if (gCarouselIndex + 2 < gCarouselCount) {
                    ITEM_AT(2).hidden = 0;
                    ITEM_AT(2).angles.y = -2048;
                    ITEM_AT(2).transformsReady = 0;
                }
                gCarouselIndex++;
            }
        }
    }

    if (gInventoryTurning == 1) {
        if (gInventoryTurnFramesLeft) {
            ITEM_AT(0).angles.y += gInventoryTurnStep;
            ITEM_AT(0).transformsReady = 0;
            if (gCarouselIndex + 2 < gCarouselCount) {
                ITEM_AT(2).angles.y += gInventoryTurnStep;
                ITEM_AT(2).transformsReady = 0;
            }
            if (gCarouselIndex - 2 >= 0) {
                ITEM_AT(-2).angles.y += gInventoryTurnStep;
                ITEM_AT(-2).transformsReady = 0;
            }
            if (gCarouselIndex - 1 >= 0) {
                ITEM_AT(-1).angles.y += gInventoryTurnStep;
                ITEM_AT(-1).transformsReady = 0;
            }
            if (gCarouselIndex + 1 < gCarouselCount) {
                ITEM_AT(1).angles.y += gInventoryTurnStep;
                ITEM_AT(1).transformsReady = 0;
            }
            gInventoryTurnFramesLeft--;
        } else {
            if (gCarouselCount) {
                if (gCarouselIndex + 2 < gCarouselCount) {
                    ITEM_AT(2).hidden = 1;
                }
                if (gCarouselIndex - 2 >= 0) {
                    ITEM_AT(-2).hidden = 1;
                }
            }
            gInventoryTurning = 0;
        }
    }
    for (i = 0; i < gCarouselCount; i++) {
        gCarouselEntries[i].model->root->rotation.y -= 80;
        gCarouselEntries[i].model->actor.transformsReady = 0;
    }
}
