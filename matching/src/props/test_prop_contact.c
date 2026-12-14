#include "room_actors.h"
#include "props.h"

s32 test_prop_contact(RoomActor *prop, RoomActor *other)
{
    RoomPoint first, second, delta;

    if (contact_test_objects(other, prop, &first, &second)) {
        delta.x = delta.y = delta.z = 0;
        if (contact_resolve_motion(&first, &other->velocity, &second, &delta, 0xFFFF)) {
            return 1;
        }
    }
    return 0;
}
