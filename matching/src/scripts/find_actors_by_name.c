#include "room_script.h"
#include "game_strings.h"

extern RoomActor *gScriptActorHead;

RoomActor *find_actors_by_name(const char *name) {
    RoomActor *actor;
    RoomActor *matches = NULL;

    for (actor = gScriptActorHead; actor != NULL; actor = actor->groupNext) {
        RoomScriptActor *script = (RoomScriptActor *)actor;
        if (compare_strings(script->state.name, name) == 0) {
            actor->matchNext = matches;
            matches = actor;
        }
    }
    return matches;
}
