#include "room_runtime.h"

s32 run_episode_rooms(void) {
    s32 failed = 0;
    s32 entered = 1;
    s32 room;

    while (!failed && !gExitEpisode) {
        room = find_room_index(gRoomName);
        if (room != -1) {
            gHudMode = 0;
            gStopObjectUpdates = 0;
            gRestoreCheckpoint = 0;
            entered = enter_room(room);
            if (entered) {
                if (gDemoActive && !start_named_cutscene(gDemoCutscene)) {
                    gDemoActive = 0;
                    gRestoreCheckpoint = 0;
                    gLoadSaveRequested = 0;
                    gExitRoom = 1;
                    gExitEpisode = 1;
                    gReturnToTitle = 1;
                    gStopObjectUpdates = 1;
                }
                run_room_loop();
                leave_room();
                if (!gExitEpisode && gRestoreCheckpoint) {
                    restore_episode_checkpoint();
                    gRestoreCheckpoint = 0;
                }
            } else {
                failed = 1;
            }
        } else {
            entered = 0;
            failed = 1;
        }
    }
    return entered;
}
