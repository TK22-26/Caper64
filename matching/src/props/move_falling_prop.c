#include "props.h"

void move_falling_prop(RoomActor *self, RoomPoint *acceleration)
{
    self->position.x += self->velocity.x / 0x1000;
    self->position.y += self->velocity.y / 0x1000;
    self->position.z += self->velocity.z / 0x1000;
    if (self->position.y < 0) {
        object_destroy(self);
    }
}
