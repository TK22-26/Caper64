#include "room_script.h"

extern RoomActor *D_800BBAA0;
extern s32 compare_strings(const char *a, const char *b);

RoomActor *find_actors_by_name(const char *name) {
    RoomActor *actor;
    RoomActor *matches = NULL;

    for (actor = D_800BBAA0; actor != NULL; actor = actor->next) {
        RoomScriptActor *script = (RoomScriptActor *)actor;
        if (compare_strings(script->state.name, name) == 0) {
            actor->match = matches;
            matches = actor;
        }
    }
    return matches;
}
