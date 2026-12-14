#include "room_script.h"

extern RoomActor *D_800BBAA0;

RoomActor *find_actors_by_id(s32 id) {
    RoomActor *actor;
    RoomActor *matches = NULL;

    for (actor = D_800BBAA0; actor != NULL; actor = actor->next) {
        RoomScriptActor *script = (RoomScriptActor *)actor;
        if (script->state.id == id) {
            actor->match = matches;
            matches = actor;
        }
    }
    return matches;
}
