#include "room_script.h"

extern RoomActor *gScriptActorHead;

RoomActor *find_actors_by_id(s32 id) {
    RoomActor *actor;
    RoomActor *matches = NULL;

    for (actor = gScriptActorHead; actor != NULL; actor = actor->groupNext) {
        RoomScriptActor *script = (RoomScriptActor *)actor;
        if (script->state.id == id) {
            actor->matchNext = matches;
            matches = actor;
        }
    }
    return matches;
}
