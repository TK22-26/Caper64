#include "room_script.h"
#include "room_text.h"

extern const char D_80093424[];
extern RoomTextDirectory *D_800C15A8;
void update_script_actor(RoomScriptActor *body);
s32 dispatch_script_contact(RoomActor *actor, RoomActor *other);
void release_actor_audio(RoomScriptActor *body);
void position_script_actor(RoomActor *actor, RoomPoint *position);

RoomScriptActor *create_script_actor(RoomSpawn *spawn)
{
    RoomModel *model = resource_load_models(D_800C0D88, spawn->model);
    RoomScriptActor *body;
    RoomScriptState *state;

    if (model) {
        body = object_create(D_800BBB18, 12, (RoomUpdate)update_script_actor,
                             dispatch_script_contact, (RoomUpdate)release_actor_audio,
                             position_script_actor, sizeof(RoomScriptState) + model->jointCount * sizeof(void *));
        if (body) {
            state = &body->state;
            if (resource_populate_nodes(D_800C0D88, &body->actor,
                                        resource_load_models(D_800C0D88, D_80093424), &state->model, NULL) &&
                resource_populate_nodes(D_800C0D88, &body->actor, model, state->joints, state->model)) {
                copy_string(state->name, spawn->model);
                copy_string(state->scriptName, spawn->script);
                body->actor.position = spawn->position;
                body->actor.angles = spawn->angles;
                body->actor.scale = spawn->scale;
                state->frame = 0;
                state->clip = NULL;
                state->path.spline = NULL;
                state->shadow = NULL;
                state->voice = NULL;
                state->resumePending = 0;
                state->mode = 0;
                state->floorId = 0;
                state->id = 0;
                state->timer = 0;
                state->pitch = 4096;
                state->collision = 0;
                state->song = NULL;
                state->completed = 1;
                state->floor = NULL;
                state->flags[0] = state->flags[1] = state->flags[2] = state->flags[3] = 0;
                state->variables[0] = state->variables[1] = state->variables[2] = state->variables[3] = 0;
                state->variables[4] = state->variables[5] = state->variables[6] = state->variables[7] = 0;
                object_compute_radius(&body->actor);

                state->script = resolve_text_key(D_800C15A8, state->scriptName);
                if (!state->script ||
                    initialize_script(state->script, &body->actor, state, 0, 0, 0, NULL) != 1) {
                    return body;
                }
            }
            object_destroy(body);
        }
    }
    return NULL;
}
