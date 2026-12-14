#include "game_dialogue.h"

void scan_button_codes(u16 *current, u16 *previous);

enum { BUTTON_A = 0x8000, BUTTON_B = 0x4000, BUTTON_START = 0x1000 };

void update_dialogue_input(RoomPad *current, RoomPad *previous, s32 pendingFrames) {
    s32 lines;

    scan_button_codes(&current->buttons, &previous->buttons);
    if (D_800BB4C8 && (current->buttons & BUTTON_START) && !(previous->buttons & BUTTON_START)) {
        D_800BB4C8 = 0;
        D_800BFDA8 = 1;
        D_800BB0B4 = 0;
        D_800BFB88 = 1;
        D_800BBB0C = 1;
        D_800BB0E8 = 1;
        D_800B2E44 = 12;
        D_800BFB68 = 0;
        D_800BB16C = 0;
        D_800C0BA2 = 0;
        D_800BAFE0 = 0;
        D_800B2FC4 = 0;
        D_800BB098 = (255 << 16) / D_800B2E44;
    }

    switch ((u32)D_800BB014) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            if (D_800BB4C8) {
                if (--D_800B3290 == 0) {
                    lines = D_800C0268 - D_800C0E14;
                    if (lines > D_800BB9D4) {
                        lines = D_800BB9D4;
                    }
                    D_800B3290 = lines * 20 + 15;
                    if (D_800C0E14 + lines >= D_800C0268) {
                        D_800BB014 = 0;
                    } else {
                        D_800C0E14 += D_800BB9D4;
                        if (D_800C0E14 >= D_800C0268) {
                            D_800C0E14 = D_800C0268 - 1;
                        }
                    }
                }
            } else {
                lines = D_800C0268 - D_800C0E14;
                if (lines > D_800BB9D4) {
                    lines = D_800BB9D4;
                }
                if ((current->buttons & BUTTON_A) && !(previous->buttons & BUTTON_A)) {
                    if (D_800C0E14 + lines >= D_800C0268) {
                        D_800BB014 = 0;
                        previous->buttons = current->buttons;
                    } else {
                        D_800C0E14 += D_800BB9D4;
                        if (D_800C0E14 >= D_800C0268) {
                            D_800C0E14 = D_800C0268 - 1;
                        }
                    }
                }
                if ((current->buttons & BUTTON_B) && !(previous->buttons & BUTTON_B)) {
                    D_800C0E14 -= D_800BB9D4;
                    if (D_800C0E14 < 0) {
                        D_800C0E14 = 0;
                    }
                }
            }
            break;
    }
}
