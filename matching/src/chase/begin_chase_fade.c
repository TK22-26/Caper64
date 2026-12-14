#include "riders.h"

extern s32 D_800B2E44, D_800B2FC4, D_800BB098;
extern u8 D_800BAFE0, D_800C0BA2, D_800BB16C, D_800BFB68;

void begin_chase_fade(Rider *rider, RideState *ride) {
    (void)rider;
    D_800B2E44 = 12;
    D_800BAFE0 = 0;
    D_800C0BA2 = 0;
    D_800BB16C = 0;
    D_800BFB68 = 0;
    D_800B2FC4 = 0;
    D_800BB098 = (255 << 16) / D_800B2E44;
    ride->state = 3;
}
