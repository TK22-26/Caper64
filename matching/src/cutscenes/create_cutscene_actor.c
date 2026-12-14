#include "game_strings.h"
#include "room_cinema.h"
#include "room_runtime.h"

extern const char gCutsceneRootKey[];

CutsceneActor *create_cutscene_actor(CutsceneDirector *director, CutsceneTrack *track)
{
    RoomModel *model = resource_load_models(gResourceCatalog, track->name);
    CutsceneActor *actor;
    CutsceneState *state;

    if (model) {
        actor = object_create(gRoomActorList, 15, (RoomUpdate)update_cutscene_actor, NULL,
                              (RoomUpdate)release_cutscene_item, NULL,
                              sizeof(CutsceneState) + model->jointCount * sizeof(void *));
        if (actor) {
            state = &actor->state;
            if (resource_populate_nodes(gResourceCatalog, &actor->actor,
                                        resource_load_models(gResourceCatalog, gCutsceneRootKey),
                                        &state->model, NULL) &&
                resource_populate_nodes(gResourceCatalog, &actor->actor, model, state->joints, state->model)) {
                copy_string(state->name, track->name);
                state->script = track->commands;
                state->director = director;
                state->reserved9C = 0;
                state->shadow = NULL;
                state->soundBank = 0;
                state->pitch = 4096;
                state->sound = NULL;
                state->soundHandle = 0;
                state->item = NULL;
                if (gFadeFramesLeft) {
                    state->phase = 8;
                } else {
                    state->phase = gCutsceneTrackReady = 1;
                }
                actor->actor.hidden = 1;
                object_compute_radius(&actor->actor);
                return actor;
            }
            object_destroy(actor);
        }
    }
    return NULL;
}
