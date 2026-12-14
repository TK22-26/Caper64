#include "riders.h"

void finish_rider_reaction(Rider *rider, RideState *ride)
{
    if (!ride->state) {
        return;
    }
    if (ride->state == 1) {
        ride->reacting = 0;
        ride->countdown = 0;
        ride->state = 0;
        ride->current = ride->previous;
    }
}
