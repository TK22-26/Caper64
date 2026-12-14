#include "riders.h"

extern char D_80093D40[];

MeshRecord52 *find_mesh_record_52(MeshIndex *index, const char *name);
SoundSource *create_actor_sound(SoundActor *actor, s32 effect);

Rider *spawn_rider(void) {
    RoomPoint angles;
    Float3 position;
    RoomModel *model, *root;
    MeshRecord52 *point;
    RideState *ride;
    /* On missing course data the original returns the incoming value of s1. */
    Rider *rider;

    point = find_mesh_record_52(D_800B2F70, D_80095560->riderPoint);
    if (!point) {
        goto done;
    }
    model = resource_load_models(D_800C0D88, D_80095560->riderModel);
    if (!model) {
        goto done;
    }
    rider = object_create(D_800BBB18, 17, tick_rider, rider_contact, (RoomUpdate)stop_rider_sound,
                          NULL, sizeof(RideState) + sizeof(void *) * model->jointCount);
    if (!rider) {
        goto done;
    }
    ride = &rider->state;
    root = resource_load_models(D_800C0D88, D_80093D40);
    if (!resource_populate_nodes(D_800C0D88, &rider->actor, root, &ride->root, NULL)) {
        goto done;
    }
    if (!resource_populate_nodes(D_800C0D88, &rider->actor, model, ride->joints, ride->root)) {
        goto done;
    }
    ride->previous = resource_load_commands(D_800C0D88, D_80095560->ride);
    if (!ride->previous) {
        goto done;
    }
    ride->steer = resource_load_commands(D_800C0D88, D_80095560->steer);
    ride->bump = resource_load_commands(D_800C0D88, D_80095560->bumpClip);
    if (!ride->bump) {
        goto done;
    }
    ride->fall = resource_load_commands(D_800C0D88, D_80095560->fallClip);
    if (!ride->fall) {
        goto done;
    }
    ride->state = 0;
    ride->countdown = 0;
    ride->reacting = 0;
    ride->invulnerable = 0;
    ride->pause = 0;
    ride->state = 0; /* Repeated in both cartridges. */
    ride->lastYaw = 0;
    ride->acceleration.x = 0;
    ride->acceleration.y = 0;
    ride->acceleration.z = 0;
    ride->reserved2C = 0;
    ride->speed = 0;
    ride->current = ride->previous;

    initialize_spline_cursor(&D_80095598, D_80095564, D_80095560->riderSegment,
                             D_80095560->riderTime, 1, 0, 20.0f, 0, 1);
    spline_position_and_angles(&D_80095598, &position, &angles);
    rider->actor.angles.y = ride->pathYaw = (angles.y & 0xFFF) + 4096;
    rider->actor.position.x = position.x;
    rider->actor.position.y = point->position.y;
    rider->actor.position.z = position.z;
    ride->sound = NULL;
    if (D_80095560->motor) {
        ride->sound = create_actor_sound((SoundActor *)rider, D_80095560->motor);
    }
    ride->floor = find_floor_triangle(D_800B2F70, &rider->actor.position);
    if (ride->floor) {
        ride->cueBase = ride->floor->id;
    }
    animation_apply_frame(&rider->actor, ride->joints, ride->previous, 0, NULL);
    object_compute_radius(&rider->actor);
done:
    return rider;
}
