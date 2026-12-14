#include "room_cinema.h"

CutsceneActor *find_cutscene_actors(const char *name)
{
    RoomActor *actor = D_800BBAAC;
    RoomActor *matches = NULL;

    while (actor) {
        if (!compare_strings(((CutsceneActor *)actor)->state.name, name)) {
            actor->match = matches;
            matches = actor;
        }
        actor = actor->next;
    }
    return (CutsceneActor *)matches;
}
