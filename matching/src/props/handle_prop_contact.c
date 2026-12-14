#include "room_actors.h"

s32 test_prop_contact(RoomActor *prop, RoomActor *other);

s32 handle_prop_contact(RoomActor *prop, RoomActor *other)
{
    return test_prop_contact(prop, other);
}
