#include "game_dialogue.h"

void begin_courage_boost(void) {
    gCourageBoostActive = 1;
    gPlayerCourage = 7;
    gCourageBlueMin = 128;
    gCourageBlueMax = 224;
    gCourageBlue = 129;
    gCourageAlpha = 255;
    gCourageGreenMin = 0;
    gCourageRedMin = 0;
    gCourageAlphaMin = 0;
    gCourageGreenMax = 0;
    gCourageRedMax = 0;
    gCourageAlphaMax = 0;
    gCourageGreen = 0;
    gCourageRed = 0;
    gCourageBlueStep = 2;
    gCourageGreenStep = 0;
    gCourageRedStep = 0;
    gCourageAlphaStep = 0;
    play_sound_effect(NULL, 0x76, 0, 4096);
}
