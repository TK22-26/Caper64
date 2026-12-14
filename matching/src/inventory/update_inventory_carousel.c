#include "room_inventory.h"
#include "game_dialogue.h"

enum {
    INVENTORY_R = 0x10, INVENTORY_RIGHT = 0x100, INVENTORY_LEFT = 0x200,
    INVENTORY_Z = 0x2000, INVENTORY_B = 0x4000, INVENTORY_A = 0x8000
};

extern RoomActor *D_800B3288;
void object_update_one(RoomActor *actor);

#define PRESSED(button) ((current->buttons & (button)) && !(previous->buttons & (button)))
#define ITEM_AT(offset) (D_80094DC4[D_80094DD4 + (offset)].model->actor)

void update_inventory_carousel(RoomPad *current, RoomPad *previous)
{
    s32 i;

    object_update_one(D_800B3288);
    if (PRESSED(INVENTORY_Z) || PRESSED(INVENTORY_R)) {
        D_80094DC0 = 1;
        play_sound_effect(NULL, 210, 0, 4096);
    } else if (!D_80094DD8) {
        if (D_80094DC8 && PRESSED(INVENTORY_A)) {
            if (D_800C0BA4 == -1) {
                D_800C0BA4 = D_80094DC4[D_80094DD4].id;
                play_sound_effect(NULL, 209, 0, 4096);
            } else if (D_800C0BA4 != D_80094DC4[D_80094DD4].id) {
                D_800C0BA4 = D_80094DC4[D_80094DD4].id;
                play_sound_effect(NULL, 209, 0, 4096);
            } else {
                D_800C0BA4 = -1;
                play_sound_effect(NULL, 210, 0, 4096);
            }
        } else if (PRESSED(INVENTORY_B)) {
            D_80094DC0 = 1;
            play_sound_effect(NULL, 210, 0, 4096);
        } else if (D_80094DC8 && ((current->x < -40 && previous->x > -40) ||
                                   PRESSED(INVENTORY_LEFT))) {
            if (D_80094DD4 > 0) {
                play_sound_effect(NULL, 209, 0, 4096);
                D_80094DCC = -128;
                D_80094DD0 = 8;
                D_80094DD8 = 1;
                ITEM_AT(0).hidden = 0;
                ITEM_AT(0).transformValid = 0;
                if (D_80094DD4 - 2 >= 0) {
                    ITEM_AT(-2).hidden = 0;
                    ITEM_AT(-2).angles.y = 2048;
                    ITEM_AT(-2).transformValid = 0;
                }
                D_80094DD4--;
            }
        } else if (D_80094DC8 && ((current->x > 40 && previous->x < 40) ||
                                   PRESSED(INVENTORY_RIGHT))) {
            if (D_80094DD4 < D_80094DC8 - 1) {
                play_sound_effect(NULL, 209, 0, 4096);
                D_80094DCC = 128;
                D_80094DD0 = 8;
                D_80094DD8 = 1;
                ITEM_AT(0).hidden = 0;
                ITEM_AT(0).transformValid = 0;
                if (D_80094DD4 + 2 < D_80094DC8) {
                    ITEM_AT(2).hidden = 0;
                    ITEM_AT(2).angles.y = -2048;
                    ITEM_AT(2).transformValid = 0;
                }
                D_80094DD4++;
            }
        }
    }

    if (D_80094DD8 == 1) {
        if (D_80094DD0) {
            ITEM_AT(0).angles.y += D_80094DCC;
            ITEM_AT(0).transformValid = 0;
            if (D_80094DD4 + 2 < D_80094DC8) {
                ITEM_AT(2).angles.y += D_80094DCC;
                ITEM_AT(2).transformValid = 0;
            }
            if (D_80094DD4 - 2 >= 0) {
                ITEM_AT(-2).angles.y += D_80094DCC;
                ITEM_AT(-2).transformValid = 0;
            }
            if (D_80094DD4 - 1 >= 0) {
                ITEM_AT(-1).angles.y += D_80094DCC;
                ITEM_AT(-1).transformValid = 0;
            }
            if (D_80094DD4 + 1 < D_80094DC8) {
                ITEM_AT(1).angles.y += D_80094DCC;
                ITEM_AT(1).transformValid = 0;
            }
            D_80094DD0--;
        } else {
            if (D_80094DC8) {
                if (D_80094DD4 + 2 < D_80094DC8) {
                    ITEM_AT(2).hidden = 1;
                }
                if (D_80094DD4 - 2 >= 0) {
                    ITEM_AT(-2).hidden = 1;
                }
            }
            D_80094DD8 = 0;
        }
    }
    for (i = 0; i < D_80094DC8; i++) {
        D_80094DC4[i].model->root->angles.y -= 80;
        D_80094DC4[i].model->actor.transformValid = 0;
    }
}
