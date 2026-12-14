#include "props.h"

s32 on_toss_contact(RoomActor *obstacle, RoomActor *moving)
{
    return toss_contact(obstacle, moving);
}
