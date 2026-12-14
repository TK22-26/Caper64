#include "room_catch.h"

s32 filter_catch_contact(RoomActor *catcher, RoomActor *other)
{
    if (other->type == 10) {
        return resolve_catch_contact(catcher, other);
    }
    return 0;
}
