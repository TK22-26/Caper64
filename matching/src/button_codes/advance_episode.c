#include "room_script.h"

extern s32 gDemoActive;
extern s32 gExitRoom;
extern s32 gStopObjectUpdates;
extern s32 gExitEpisode;
extern u32 gEpisodeIndex;

void advance_episode(void)
{
    if (!gDemoActive) {
        gExitRoom = 1;
        gStopObjectUpdates = 1;
        gExitEpisode = 1;
        if (++gEpisodeIndex >= 4) {
            gEpisodeIndex = 0;
        }
    }
}
