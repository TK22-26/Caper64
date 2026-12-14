#include "props.h"

void accelerate_falling_prop(RoomActor *self, RoomPoint *acceleration)
{
    self->velocity.x += acceleration->x;
    self->velocity.y += acceleration->y;
    self->velocity.z += acceleration->z;
}
