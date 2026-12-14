#include "room_actors.h"

void hit_player(RoomPlayer *player, s32 delta, s32 cooldown)
{
    RoomPlayerState *state = &player->state;

    if (!gCourageBoostActive && !state->cooldown) {
        adjust_player_courage(delta);
        state->idleTimer = 1350;
        state->action = 8;
        state->pace = 0;
        state->cooldown = cooldown;
        player->actor.velocity.x = 0;
        player->actor.velocity.y = 0;
        player->actor.velocity.z = 0;
        state->animate = 1;
        state->finishOnWrap = 1;
        state->steeringYaw = state->cameraYaw;
        state->clip = state->hurt;
        if (gPlayerCourage < 4) {
            state->clip = state->hurtWeak;
        }
        state->frame = 0;
    }
}
