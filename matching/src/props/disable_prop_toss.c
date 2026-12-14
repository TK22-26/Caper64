#include "props.h"

void disable_prop_toss(ThrowingActor *self)
{
    self->state.canToss = 0;
}
