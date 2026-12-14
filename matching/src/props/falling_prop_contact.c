#include "props.h"

s32 falling_prop_contact(RoomActor *obstacle, RoomActor *moving) {
    RoomPoint point, other, delta;

    if (contact_test_objects(moving, obstacle, &point, &other)) {
        delta.x = delta.y = delta.z = 0;
        if (contact_resolve_motion(&point, &moving->velocity, &other, &delta, 0xFFFF)) {
            moving->velocity.x -= moving->velocity.x >> 3;
            moving->velocity.y -= moving->velocity.y >> 3;
            moving->velocity.z -= moving->velocity.z >> 3;
            return 1;
        }
    }
    return 0;
}
