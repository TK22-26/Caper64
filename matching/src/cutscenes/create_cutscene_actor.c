#include "room_cinema.h"

extern const char D_80093528[];

CutsceneActor *create_cutscene_actor(CutsceneDirector *director, CutsceneTrack *track)
{
    RoomModel *model = resource_load_models(D_800C0D88, track->name);
    CutsceneActor *actor;
    CutsceneState *state;

    if (model) {
        actor = object_create(D_800BBB18, 15, (RoomUpdate)update_cutscene_actor, NULL,
                              (RoomUpdate)release_cutscene_item, NULL,
                              sizeof(CutsceneState) + model->jointCount * sizeof(void *));
        if (actor) {
            state = &actor->state;
            if (resource_populate_nodes(D_800C0D88, &actor->actor,
                                        resource_load_models(D_800C0D88, D_80093528),
                                        &state->model, NULL) &&
                resource_populate_nodes(D_800C0D88, &actor->actor, model, state->joints, state->model)) {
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
                if (D_800B2E44) {
                    state->phase = 8;
                } else {
                    state->phase = D_800C15C8 = 1;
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
