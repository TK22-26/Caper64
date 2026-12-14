#include "room_motion.h"
#include "room_script.h"
#include "room_text.h"
#include "game_strings.h"

extern RoomTextDirectory *gEpisodeScripts;

void move_player_on_floor(RoomActor *actor, RoomPlayerState *state, s32 allowCamera)
{
    RoomPoint move;
    RoomFloor *next;
    RoomScript *script;

    move = actor->velocity;
    move_on_triangle_mesh(gRoomMesh, state->floor, &next, &actor->position,
                          &move, &actor->velocity, 70, 0);
    actor->velocity = move;
    state->floor = next;
    actor->position.x += move.x / 4096;
    actor->position.y += move.y / 4096;
    actor->position.z += move.z / 4096;
    actor->position.y = plane_height(state->floor, &actor->position);

    /* A floor script receives enter, stay and leave notifications. */
    if (string_length(next->name)) {
        script = resolve_text_key(gEpisodeScripts, next->name);
        if (script) {
            if (state->trigger != script) {
                if (state->trigger) {
                    update_script(state->trigger, NULL, NULL, 0, -1, next->id, NULL);
                }
                update_script(script, NULL, NULL, 0, 1, next->id, NULL);
                state->trigger = script;
            } else {
                update_script(script, NULL, NULL, 0, 0, next->id, NULL);
            }
        } else if (state->trigger) {
            update_script(state->trigger, NULL, NULL, 0, -1, next->id, NULL);
            state->trigger = NULL;
        }
    } else if (state->trigger) {
        update_script(state->trigger, NULL, NULL, 0, -1, next->id, NULL);
        state->trigger = NULL;
    }
    if (allowCamera && next->shot && state->action == 0) {
        gActiveCamera[0] = &state->camera;
        state->eye = next->shot->eye;
        state->cameraYaw = -heading_integer(-next->shot->eye.z, next->shot->eye.x,
                                            -next->shot->target.z, next->shot->target.x);
        set_player_camera((RoomPlayer *)actor, next->shot);
    }
    actor->transformsReady = 0;
}
