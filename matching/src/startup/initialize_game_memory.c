#include "game_controller.h"
#include "heap.h"
#include "startup.h"

extern u8 gGameHeapStart[];
extern s32 gInitialPadCount;

s32 initialize_game_memory(void) {
    if (resource_arena_initialize(gGameHeapStart, 0x8038F800U - (u32)gGameHeapStart)) {
        if (controller_initialize(&gInitialPadCount, 12)) {
            return 1;
        }
    }
    return 0;
}
