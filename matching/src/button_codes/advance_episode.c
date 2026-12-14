#include "game_controller.h"
#include "room_runtime.h"
#include "room_script.h"

void advance_episode(u32 index)
{
    if (!gDemoActive) {
        gExitRoom = 1;
        gStopObjectUpdates = 1;
        gExitEpisode = 1;
        if ((u32)++gEpisodeIndex >= 4) {
            gEpisodeIndex = 0;
        }
    }
}
