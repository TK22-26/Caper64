#include "room_cinema.h"
#include "game_strings.h"

CutsceneActor *create_cutscene_item(const char *name)
{
    RoomModel *model = resource_load_models(gResourceCatalog, name);
    CutsceneActor *actor;

    if (model) {
        actor = object_create(gRoomActorList, 15, NULL, NULL, NULL, NULL,
                              sizeof(CutsceneState) + model->jointCount * sizeof(void *));
        if (actor) {
            CutsceneState *state = &actor->state;
            if (resource_populate_nodes(gResourceCatalog, &actor->actor, model, state->joints, NULL)) {
                copy_string(state->name, name);
                state->shadow = NULL;
                object_compute_radius(&actor->actor);
                return actor;
            }
            object_destroy(actor);
        }
    }
    return NULL;
}
