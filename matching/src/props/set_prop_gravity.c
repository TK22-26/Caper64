#include "props.h"

void set_prop_gravity(RoomActor *self, RoomPoint *acceleration)
{
    acceleration->y = -0x2000;
}
