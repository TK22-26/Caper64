#include "game_dialogue.h"

void begin_courage_boost(void) {
    D_800B2FE8 = 1;
    D_800BAFF4 = 7;
    D_800BAFBC = 128;
    D_800B31B0 = 224;
    D_800C0E08 = 129;
    D_800B5872 = 255;
    D_800B3398 = 0;
    D_800C0BA0 = 0;
    D_800BB0B0 = 0;
    D_800C0E18 = 0;
    D_800BBA6C = 0;
    D_800C08C1 = 0;
    D_800BBA15 = 0;
    D_800BAFFC = 0;
    D_800C0DEC = 2;
    D_800BBA1C = 0;
    D_800BB024 = 0;
    D_800BFB84 = 0;
    play_sound_effect(NULL, 0x76, 0, 4096);
}
