#ifndef CAPER_GAME_DIALOGUE_H
#define CAPER_GAME_DIALOGUE_H

#include "game_controller.h"
#include "room_runtime.h"
#include "screen_text.h"

enum { LINE_OFFSET, LINE_LENGTH, LINE_WORDS };

extern ScreenFont gGameFont;
extern s32 gDialogueLines[];
extern ScreenSprite *gNextPageMarker, *gLastPageMarker, *gDialogueFrame;
extern char *gDialogueText;
extern s32 gFadeFramesLeft, gFadeAlphaQ16, gDemoPageTimer, gFadeStepQ16;
extern s32 gLinesPerPage, gDialogueLineCount, gDialogueFirstLine;
extern s32 gDialogueWidth, gDialogueX, gDialogueFrameY, gDialoguePadding;
extern s32 gDialogueY, gDialogueFrameX, gDialogueHeight, gDialogueMaxHeight;
extern s32 gDialogueScaleY, gDialogueScaleX;
extern u8 gFadeAlpha, gFadeBlue, gFadeGreen, gFadeRed;

extern s32 gCourageBoostActive;
extern u8 gCourageBlueMax, gCourageGreenMin, gCourageAlpha, gCourageBlueMin, gCourageRed;
extern u8 gCourageAlphaMin, gCourageGreen, gCourageRedMax;
extern u8 gCourageAlphaMax, gCourageRedMin, gCourageBlue, gCourageGreenMax;
extern s8 gCourageRedStep, gCourageGreenStep, gCourageAlphaStep, gCourageBlueStep;

void update_dialogue_input(RoomPad *current, RoomPad *previous, s32 pendingFrames);
void prepare_dialogue_box(void);

#endif
