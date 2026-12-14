#include "riders.h"

extern s32 gFadeFramesLeft, gFadeAlphaQ16, gFadeStepQ16;
extern u8 gFadeRed, gFadeGreen, gFadeBlue, gFadeAlpha;

void begin_chase_fade(Rider *rider, RideState *ride) {
    (void)rider;
    gFadeFramesLeft = 12;
    gFadeRed = 0;
    gFadeGreen = 0;
    gFadeBlue = 0;
    gFadeAlpha = 0;
    gFadeAlphaQ16 = 0;
    gFadeStepQ16 = (255 << 16) / gFadeFramesLeft;
    ride->state = 3;
}
