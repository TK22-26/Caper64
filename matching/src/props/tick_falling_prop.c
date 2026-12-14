#include "props.h"

void tick_falling_prop(RoomActor *self)
{
    RoomPoint *acceleration = (RoomPoint *)(self + 1);

    if (!self->suspended) {
        move_falling_prop(self, acceleration);
        set_prop_gravity(self, acceleration);
        accelerate_falling_prop(self, acceleration);
        self->transformValid = 0;
    }
}
