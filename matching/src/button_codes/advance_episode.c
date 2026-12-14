#include "room_script.h"

extern s32 D_800BB4C8;
extern s32 D_800BFB88;
extern s32 D_800BFDA8;
extern s32 D_800BBB0C;
extern u32 D_800BB9D0;

void advance_episode(void)
{
    if (!D_800BB4C8) {
        D_800BFB88 = 1;
        D_800BFDA8 = 1;
        D_800BBB0C = 1;
        if (++D_800BB9D0 >= 4) {
            D_800BB9D0 = 0;
        }
    }
}
