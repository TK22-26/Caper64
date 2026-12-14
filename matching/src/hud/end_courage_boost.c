#include "game_dialogue.h"

void end_courage_boost(void) {
    gCourageRedMin = 128;
    gCourageRedMax = 224;
    gCourageRed = 129;
    gCourageAlpha = 255;
    gCourageBoostActive = 0;
    gCourageGreenMin = 0;
    gCourageBlueMin = 0;
    gCourageAlphaMin = 0;
    gCourageGreenMax = 0;
    gCourageBlueMax = 0;
    gCourageAlphaMax = 0;
    gCourageGreen = 0;
    gCourageBlue = 0;
    gCourageRedStep = 2;
    gCourageGreenStep = 0;
    gCourageBlueStep = 0;
    gCourageAlphaStep = 0;
    play_sound_effect(NULL, 0x7D, 0, 4096);
}
