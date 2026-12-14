#include "room_runtime.h"
#include "room_inventory.h"

extern s32 D_80086ED8, D_800B2FE8, D_800B327C, D_800B3280;
extern s32 D_800BAFF0, D_800BB004, D_800BB170, D_800C08C4, D_800C15C8;
extern u8 D_800BFB68, D_800BB16C, D_800C0BA2, D_800BAFE0;
extern void *D_800C0D88, *D_800BFB80;
extern u8 D_800BFB30[];
extern ScreenViewport D_800BFDB0[], D_800B3318[];
extern void initialize_perspective(s32 x, s32 y, s32 nearClip, s32 farClip,
                                   s32 width, s32 height, s32 angle, s32 offset, void *perspective);

void reset_game_globals(void) {
    D_800C0D88 = D_800BFB30;
    D_800B2FE8 = 0;
    D_80086ED8 = 0;
    D_800BFDA8 = 0;
    D_800BB4C8 = 0;
    D_800BB004 = 0;
    D_800B327C = 0;
    D_800B2E40 = NULL;
    D_800BB010 = NULL;
    D_800C023C[0] = NULL;
    D_800BBB18[0] = NULL;
    D_800BB09C = NULL;
    D_800BB038[0] = NULL;
    D_800C026C[0] = NULL;
    D_800B2FF0 = NULL;
    D_800BAFE4 = NULL;
    D_800C08C4 = 0;
    D_800BAFF0 = 0;
    D_800C15C8 = 0;
    D_800BB170 = 0;
    D_800BB0B4 = 0;
    D_800BFB80 = NULL;
    D_800B3280 = 0;
    D_800BFB68 = 0;
    D_800BB16C = 0;
    D_800C0BA2 = 0;
    D_800BAFE0 = 0;

    initialize_perspective(0x2AA, 0x1555, 50, 4096, 480, 240, 0, 0, D_800BFDB0);
    initialize_perspective(0x2AA, 0x1555, 50, 4096, 480, 240, 180, 0, D_800B3318);
}
