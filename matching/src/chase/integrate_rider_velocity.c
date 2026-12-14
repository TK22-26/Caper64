#include "riders.h"

void integrate_rider_velocity(Rider *rider, RideState *ride) {
    RoomPoint speed, rotation, local;
    Basis matrix, inverse;

    if (!ride->pause) {
        rotation.y = rider->actor.angles.y - ride->lastYaw;
        rotation.x = 0;
        rotation.z = 0;
        euler_rotation_q12(&rotation, &matrix);
        transform_wide_q12(&matrix, &rider->actor.velocity, &local);
        rider->actor.velocity.x = local.x;
        rider->actor.velocity.z = local.z;

        rotation.y = rider->actor.angles.y;
        rotation.x = 0;
        rotation.z = 0;
        euler_rotation_q12(&rotation, &matrix);
        transpose_basis(&matrix, &inverse);
        transform_wide_q12(&inverse, &rider->actor.velocity, &local);
        local.x -= local.x >> 3;
        transform_wide_q12(&matrix, &local, &rider->actor.velocity);

        if (D_800BFB50.buttons & 0x8000) {
            ride->acceleration.x -= ride->acceleration.x >> 1;
            ride->acceleration.z -= ride->acceleration.z >> 1;
        }
        rider->actor.velocity.x += ride->acceleration.x;
        rider->actor.velocity.y += ride->acceleration.y;
        rider->actor.velocity.z += ride->acceleration.z;
        speed.x = rider->actor.velocity.x >> 12;
        speed.y = 0;
        speed.z = rider->actor.velocity.z >> 12;
        ride->speed = length_int3(&speed);
        damp_rider_speed(rider, ride);
    }
}
