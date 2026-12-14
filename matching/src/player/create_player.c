#include "room_models.h"
#include "room_motion.h"

extern const char D_800935B0[], D_800935BC[];
extern const char D_800935C8[], D_800935D4[], D_800935E0[], D_800935EC[], D_800935F8[];
extern const char D_80093604[], D_80093610[], D_8009361C[], D_80093628[], D_80093634[];

void update_player(RoomPlayer *player);
void reposition_player(RoomActor *actor, RoomPoint *position);
void set_player_camera(RoomPlayer *player, RoomShot *shot);

RoomPlayer *create_player(void *spawn)
{
    RoomPoint *start = spawn;
    RoomModel *model = resource_load_models(D_800C0D88, D_800935B0);
    RoomPlayer *player;
    RoomPlayerState *state;

    if (!model) {
        return NULL;
    }
    player = object_create(D_800BBB18, 4, (RoomUpdate)update_player, default_player_contact,
                           NULL, reposition_player, sizeof(RoomPlayerState) + model->jointCount * sizeof(void *));
    if (!player) {
        return NULL;
    }
    state = &player->state;
    if (!resource_populate_nodes(D_800C0D88, &player->actor, model, state->joints, NULL)) {
        goto failed;
    }
    model = resource_load_models(D_800C0D88, D_800935BC);
    if (!model || !resource_populate_nodes(D_800C0D88, &player->actor, model, &state->shadow, NULL)) {
        goto failed;
    }

    state->rest = resource_load_commands(D_800C0D88, D_800935C8);
    if (!state->rest) {
        goto failed;
    }
    state->walk = resource_load_commands(D_800C0D88, D_800935D4);
    if (!state->walk) {
        goto failed;
    }
    state->run = resource_load_commands(D_800C0D88, D_800935E0);
    if (!state->run) {
        goto failed;
    }
    state->idleA = resource_load_commands(D_800C0D88, D_800935EC);
    if (!state->idleA) {
        goto failed;
    }
    state->idleB = resource_load_commands(D_800C0D88, D_800935F8);
    if (!state->idleB) {
        goto failed;
    }
    state->pickupLow = resource_load_commands(D_800C0D88, D_80093604);
    if (!state->pickupLow) {
        goto failed;
    }
    state->pickupHigh = resource_load_commands(D_800C0D88, D_80093610);
    if (!state->pickupHigh) {
        goto failed;
    }
    state->hurt = resource_load_commands(D_800C0D88, D_8009361C);
    if (!state->hurt) {
        goto failed;
    }
    state->hurtWeak = resource_load_commands(D_800C0D88, D_80093628);
    if (!state->hurtWeak) {
        goto failed;
    }
    state->reverse = resource_load_commands(D_800C0D88, D_80093634);
    if (!state->reverse) {
        goto failed;
    }

    ((RoomNode *)state->shadow)->scale.x = 6000;
    ((RoomNode *)state->shadow)->scale.z = 6000;
    ((RoomNode *)state->shadow)->position.y += 6;
    state->idleTimer = 1350;
    state->cooldown = 0;
    state->clip = NULL;
    state->frame = 0;
    state->animate = 0;
    state->finishOnWrap = 0;
    state->cameraYaw = 0;
    state->action = 0;
    state->waitForNeutral = 0;
    state->locked = 0;
    state->trigger = NULL;
    state->pace = 0;
    player->actor.position = start[0];
    player->actor.angles = start[1];

    state->floor = find_floor_triangle(D_800B2F70, &player->actor.position);
    if (state->floor) {
        state->floorId = state->floor->id;
        if (state->floor->shot) {
            RoomShot *shot;

            set_player_camera(player, state->floor->shot);
            shot = state->floor->shot;
            state->cameraYaw = state->steeringYaw =
                -heading_integer(-shot->eye.z, shot->eye.x, -shot->target.z, shot->target.x);
        }
    }
    animation_apply_frame(&player->actor, state->joints, state->rest, 0, NULL);
    D_800C02C8[0] = state->camera;
    object_compute_radius(&player->actor);
    return player;

failed:
    object_destroy(player);
    return NULL;
}
