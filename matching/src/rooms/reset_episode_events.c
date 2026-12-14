#include "room_runtime.h"

void reset_episode_events(void) {
    s32 room;

    for (room = 0; room < 19; room++) {
        reset_room_events(&gRoomScriptStates[room]);
    }
}
