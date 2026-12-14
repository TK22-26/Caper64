#include "room_actors.h"

extern s32 D_800BB170;
void object_pause_group(RoomActor *except, s32 kind);

void player_start_cue(RoomPlayer *player, s32 ticks)
{
    RoomPlayerState *state = &player->state;

    if (state->action == 0) {
        state->pace = 0;
        state->animate = 0;
        state->clip = NULL;
        state->finishOnWrap = 0;
        animation_apply_frame(&player->actor, state->joints, state->rest, 0, NULL);
        player->actor.transformValid = 0;
        state->action = 7;
        object_pause_group(&player->actor, 12);
        D_800BB170 = 1;
        state->idleTimer = 1350;
        state->timer = ticks;
        player->actor.velocity.x = 0;
        player->actor.velocity.y = 0;
        player->actor.velocity.z = 0;
        state->animate = 1;
        state->finishOnWrap = 1;
        state->frame = 0;
        state->steeringYaw = state->cameraYaw;
        state->clip = state->pickupHigh;
    }
}
