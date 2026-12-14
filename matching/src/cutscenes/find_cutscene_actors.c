#include "room_cinema.h"
#include "game_strings.h"

CutsceneActor *find_cutscene_actors(const char *name)
{
    RoomActor *actor = gCutsceneActorHead;
    RoomActor *matches = NULL;

    while (actor) {
        if (!compare_strings(((CutsceneActor *)actor)->state.name, name)) {
            actor->matchNext = matches;
            matches = actor;
        }
        actor = actor->groupNext;
    }
    return (CutsceneActor *)matches;
}
