#include "game_dialogue.h"

enum { BUTTON_A = 0x8000, BUTTON_B = 0x4000, BUTTON_START = 0x1000 };

void update_dialogue_input(RoomPad *current, RoomPad *previous, s32 pendingFrames) {
    s32 lines;

    scan_button_codes(&current->buttons, &previous->buttons);
    if (gDemoActive && (current->buttons & BUTTON_START) && !(previous->buttons & BUTTON_START)) {
        gDemoActive = 0;
        gStopObjectUpdates = 1;
        gLoadSaveRequested = 0;
        gExitRoom = 1;
        gExitEpisode = 1;
        gReturnToTitle = 1;
        gFadeFramesLeft = 12;
        gFadeAlpha = 0;
        gFadeBlue = 0;
        gFadeGreen = 0;
        gFadeRed = 0;
        gFadeAlphaQ16 = 0;
        gFadeStepQ16 = (255 << 16) / gFadeFramesLeft;
    }

    switch ((u32)gHudMode) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            if (gDemoActive) {
                if (--gDemoPageTimer == 0) {
                    lines = gDialogueLineCount - gDialogueFirstLine;
                    if (lines > gLinesPerPage) {
                        lines = gLinesPerPage;
                    }
                    gDemoPageTimer = lines * 20 + 15;
                    if (gDialogueFirstLine + lines >= gDialogueLineCount) {
                        gHudMode = 0;
                    } else {
                        gDialogueFirstLine += gLinesPerPage;
                        if (gDialogueFirstLine >= gDialogueLineCount) {
                            gDialogueFirstLine = gDialogueLineCount - 1;
                        }
                    }
                }
            } else {
                lines = gDialogueLineCount - gDialogueFirstLine;
                if (lines > gLinesPerPage) {
                    lines = gLinesPerPage;
                }
                if ((current->buttons & BUTTON_A) && !(previous->buttons & BUTTON_A)) {
                    if (gDialogueFirstLine + lines >= gDialogueLineCount) {
                        gHudMode = 0;
                        previous->buttons = current->buttons;
                    } else {
                        gDialogueFirstLine += gLinesPerPage;
                        if (gDialogueFirstLine >= gDialogueLineCount) {
                            gDialogueFirstLine = gDialogueLineCount - 1;
                        }
                    }
                }
                if ((current->buttons & BUTTON_B) && !(previous->buttons & BUTTON_B)) {
                    gDialogueFirstLine -= gLinesPerPage;
                    if (gDialogueFirstLine < 0) {
                        gDialogueFirstLine = 0;
                    }
                }
            }
            break;
    }
}
