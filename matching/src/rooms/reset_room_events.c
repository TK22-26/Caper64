#include "room_runtime.h"

void reset_room_events(RoomScriptState *state) {
    state->song = NULL;
    state->script = NULL;
    state->resume = NULL;
    state->voice = NULL;
    state->resumePending = 0;
    state->floor = NULL;
}
