#include "room_actors.h"

void lock_player(RoomPlayer *player)
{
    RoomPlayerState *state = &player->state;

    state->idleTimer = 1350;
    state->locked = 1;
    player->actor.velocity.x = 0;
    player->actor.velocity.y = 0;
    player->actor.velocity.z = 0;
    state->action = 9;
    state->animate = 0;
    state->clip = NULL;
    state->pace = 0;
    state->finishOnWrap = 0;
    animation_apply_frame(&player->actor, state->joints, state->rest, 0, NULL);
    player->actor.transformsReady = 0;
}
