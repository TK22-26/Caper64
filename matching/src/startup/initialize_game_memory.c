#include "game_controller.h"

s32 resource_arena_initialize(u8 *start, u32 bytes);
extern u8 D_800C2BE0[];
extern s32 D_800C0230;

s32 initialize_game_memory(void) {
    if (resource_arena_initialize(D_800C2BE0, 0x8038F800U - (u32)D_800C2BE0)) {
        if (controller_initialize(&D_800C0230, 12)) {
            return 1;
        }
    }
    return 0;
}
