#include "room_catch.h"

void begin_catch_fade(RoomActor *actor, CatchState *state)
{
    D_800B2E44 = 12;
    D_800BAFE0 = 0;
    D_800C0BA2 = 0;
    D_800BB16C = 0;
    D_800BFB68 = 0;
    D_800B2FC4 = 0;
    D_800BB098 = 0xFF0000 / D_800B2E44;
    state->phase = 9;
}
