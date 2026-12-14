#include "room_cinema.h"

void release_cutscene_item(CutsceneActor *actor)
{
    if (actor->state.item) {
        object_destroy(actor->state.item);
    }
}
