#include "riders.h"

void damp_rider_speed(Rider *rider, RideState *ride) {
    if (!ride->pause) {
        if (ride->speed < 10) {
            rider->actor.velocity.x -= rider->actor.velocity.x >> 2;
            rider->actor.velocity.z -= rider->actor.velocity.z >> 2;
        } else {
            rider->actor.velocity.x -= rider->actor.velocity.x / 10;
            rider->actor.velocity.z -= rider->actor.velocity.z / 10;
        }
    }
}
