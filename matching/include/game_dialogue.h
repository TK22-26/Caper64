#ifndef CAPER_GAME_DIALOGUE_H
#define CAPER_GAME_DIALOGUE_H

#include "game_controller.h"
#include "room_runtime.h"
#include "screen_text.h"

typedef PadInput RoomPad;

enum { LINE_OFFSET, LINE_LENGTH, LINE_WORDS };

extern ScreenFont D_80085704;
extern s32 D_800BB4F8[];
extern ScreenSprite *D_800BAFD8, *D_800BAF7C, *D_800C06B8;
extern char *D_800BB4F0;
extern s32 D_800B2E44, D_800B2FC4, D_800B3290, D_800BB098;
extern s32 D_800BB9D4, D_800C0268, D_800C0E14;
extern s32 D_800B2FF8, D_800B3868, D_800BAFDC, D_800BB01C;
extern s32 D_800BB9B8, D_800BFB24, D_800BFB90, D_800C2BD8;
extern s32 D_800BB9DC, D_800BFB74;
extern u8 D_800BFB68, D_800BB16C, D_800C0BA2, D_800BAFE0;

extern s32 D_800B2FE8;
extern u8 D_800B31B0, D_800B3398, D_800B5872, D_800BAFBC, D_800BAFFC;
extern u8 D_800BB0B0, D_800BBA15, D_800BBA6C;
extern u8 D_800C08C1, D_800C0BA0, D_800C0E08, D_800C0E18;
extern s8 D_800BB024, D_800BBA1C, D_800BFB84, D_800C0DEC;

void begin_courage_boost(void);
void end_courage_boost(void);
void update_dialogue_input(RoomPad *current, RoomPad *previous, s32 pendingFrames);
void prepare_dialogue_box(void);

#endif
