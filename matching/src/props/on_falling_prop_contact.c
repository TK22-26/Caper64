#include "props.h"

s32 on_falling_prop_contact(RoomActor *obstacle, RoomActor *moving)
{
    return falling_prop_contact(obstacle, moving);
}
