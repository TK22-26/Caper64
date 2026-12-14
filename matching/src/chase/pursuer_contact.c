#include "riders.h"
#include "room_motion.h"

static inline void slow_pursuer(PursuitState *ride) {
    ride->ramp = 5;
    ride->phase = 1;
    ride->speed = 0;
    ride->cooldown = 30;
    ride->acceleration = ride->goalSpeed / ride->ramp;
}

s32 pursuer_contact(RoomActor *actor, RoomActor *other) {
    RoomPoint stationary, point, hit;
    PursuitState *ride = &((Pursuer *)actor)->state;

    switch (other->kind) {
        case 17:
            if (contact_test_objects(other, actor, &point, &hit)) {
                if (ride->pursuit != 1) {
                    if (stagger_rider((Rider *)other, 0)) {
                        ride->pursuit = 1;
                        ride->frame = 0;
                        ride->reacting = 1;
                        ride->current = ride->strike;
                    } else {
                        slow_pursuer(ride);
                    }
                }
                return 1;
            }
            break;
        case 2:
            if (contact_test_objects(other, actor, &point, &hit) && !ride->cooldown) {
                stationary.x = stationary.y = stationary.z = 0;
                if (contact_resolve_ground_motion(&hit, &actor->velocity, &point,
                                                  &stationary, 0xFFFF)) {
                    slow_pursuer(ride);
                    return 1;
                }
            }
            break;
    }
    return 0;
}
