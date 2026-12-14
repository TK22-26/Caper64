#include "room_models.h"
#include "room_motion.h"

extern const char gPlayerModelKey[], gPlayerShadowKey[];
extern const char gPlayerRestKey[], gPlayerWalkKey[], gPlayerRunKey[], gPlayerIdleKeyA[], gPlayerIdleKeyB[];
extern const char gPlayerLowPickupKey[], gPlayerHighPickupKey[];
extern const char gPlayerHurtKey[], gPlayerWeakHurtKey[], gPlayerReverseKey[];

RoomPlayer *create_player(void *spawn)
{
    RoomPoint *start = spawn;
    RoomModel *model = resource_load_models(gResourceCatalog, gPlayerModelKey);
    RoomPlayer *player;
    RoomPlayerState *state;

    if (!model) {
        return NULL;
    }
    player = object_create(gRoomActorList, 4, (RoomUpdate)update_player, default_player_contact,
                           NULL, reposition_player, sizeof(RoomPlayerState) + model->jointCount * sizeof(void *));
    if (!player) {
        return NULL;
    }
    state = &player->state;
    if (!resource_populate_nodes(gResourceCatalog, &player->actor, model, state->joints, NULL)) {
        goto failed;
    }
    model = resource_load_models(gResourceCatalog, gPlayerShadowKey);
    if (!model || !resource_populate_nodes(gResourceCatalog, &player->actor, model, &state->shadow, NULL)) {
        goto failed;
    }

    state->rest = resource_load_commands(gResourceCatalog, gPlayerRestKey);
    if (!state->rest) {
        goto failed;
    }
    state->walk = resource_load_commands(gResourceCatalog, gPlayerWalkKey);
    if (!state->walk) {
        goto failed;
    }
    state->run = resource_load_commands(gResourceCatalog, gPlayerRunKey);
    if (!state->run) {
        goto failed;
    }
    state->idleA = resource_load_commands(gResourceCatalog, gPlayerIdleKeyA);
    if (!state->idleA) {
        goto failed;
    }
    state->idleB = resource_load_commands(gResourceCatalog, gPlayerIdleKeyB);
    if (!state->idleB) {
        goto failed;
    }
    state->pickupLow = resource_load_commands(gResourceCatalog, gPlayerLowPickupKey);
    if (!state->pickupLow) {
        goto failed;
    }
    state->pickupHigh = resource_load_commands(gResourceCatalog, gPlayerHighPickupKey);
    if (!state->pickupHigh) {
        goto failed;
    }
    state->hurt = resource_load_commands(gResourceCatalog, gPlayerHurtKey);
    if (!state->hurt) {
        goto failed;
    }
    state->hurtWeak = resource_load_commands(gResourceCatalog, gPlayerWeakHurtKey);
    if (!state->hurtWeak) {
        goto failed;
    }
    state->reverse = resource_load_commands(gResourceCatalog, gPlayerReverseKey);
    if (!state->reverse) {
        goto failed;
    }

    state->shadow->scale.x = 6000;
    state->shadow->scale.z = 6000;
    state->shadow->translation.y += 6;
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

    state->floor = find_floor_triangle(gRoomMesh, &player->actor.position);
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
    gActiveCamera[0] = &state->camera;
    object_compute_radius(&player->actor);
    return player;

failed:
    object_destroy(player);
    return NULL;
}
