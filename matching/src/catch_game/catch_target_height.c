#include "room_catch.h"

s32 catch_target_height(Catcher *catcher)
{
    CatchState *state = &catcher->state;
    return state->leftCount > state->rightCount ? state->rightHeight : state->leftHeight;
}
