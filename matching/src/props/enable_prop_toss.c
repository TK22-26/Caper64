#include "props.h"

void enable_prop_toss(ThrowingActor *self)
{
    self->state.canToss = 1;
}
