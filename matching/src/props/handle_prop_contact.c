#include "room_actors.h"
#include "props.h"

s32 handle_prop_contact(RoomActor *prop, RoomActor *other)
{
    return test_prop_contact(prop, other);
}
