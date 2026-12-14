#include "riders.h"

void accelerate_rider(Rider *rider, RideState *ride) {
    RoomPoint rotation, forward;
    Basis matrix;

    if (!ride->pause) {
        rotation.x = 0;
        rotation.y = ride->pathYaw;
        rotation.z = 0;
        euler_rotation_q12(&rotation, &matrix);
        forward.x = 0;
        forward.z = -0x2200;
        forward.y = 0;
        transform_q12(&matrix, &forward, &ride->acceleration);

        rotation.x = 0;
        rotation.y = rider->actor.angles.y;
        rotation.z = 0;
        euler_rotation_q12(&rotation, &matrix);
        forward.x = 0;
        forward.z = -0x2200;
        forward.y = 0;
        transform_q12(&matrix, &forward, &forward);
        ride->acceleration.x += forward.x;
        ride->acceleration.z += forward.z;
        ride->acceleration.y = 0;
    }
}
