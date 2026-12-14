#include "room_catch.h"

void begin_catch_fade(RoomActor *actor, CatchState *state)
{
    gFadeFramesLeft = 12;
    gFadeRed = 0;
    gFadeGreen = 0;
    gFadeBlue = 0;
    gFadeAlpha = 0;
    gFadeAlphaQ16 = 0;
    gFadeStepQ16 = 0xFF0000 / gFadeFramesLeft;
    state->phase = 9;
}
