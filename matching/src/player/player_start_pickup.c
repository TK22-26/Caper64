#include "room_actors.h"

extern s32 gPlayerActionBusy;

void player_start_pickup(RoomPlayer *player, RoomActor *item)
{
    RoomPlayerState *state = &player->state;

    if (state->action == 0) {
        state->pace = 0;
        state->animate = 0;
        state->clip = NULL;
        state->finishOnWrap = 0;
        animation_apply_frame(&player->actor, state->joints, state->rest, 0, NULL);
        player->actor.transformsReady = 0;
        state->action = 1;
        state->item = item;
        object_pause_group(&player->actor, 12);
        state->timer = 12;
        state->zoomStep = 0x5000;
        state->screenHeight = 0xF0000;
        gPlayerActionBusy = 1;
        state->idleTimer = 1350;
        player->actor.velocity.x = 0;
        player->actor.velocity.y = 0;
        player->actor.velocity.z = 0;
        state->steeringYaw = state->cameraYaw;
    }
}
