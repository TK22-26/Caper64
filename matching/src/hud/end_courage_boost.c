#include "game_dialogue.h"

void end_courage_boost(void) {
    D_800C0BA0 = 128;
    D_800BBA6C = 224;
    D_800BAFFC = 129;
    D_800B5872 = 255;
    D_800B2FE8 = 0;
    D_800B3398 = 0;
    D_800BAFBC = 0;
    D_800BB0B0 = 0;
    D_800C0E18 = 0;
    D_800B31B0 = 0;
    D_800C08C1 = 0;
    D_800BBA15 = 0;
    D_800C0E08 = 0;
    D_800BB024 = 2;
    D_800BBA1C = 0;
    D_800C0DEC = 0;
    D_800BFB84 = 0;
    play_sound_effect(NULL, 0x7D, 0, 4096);
}
