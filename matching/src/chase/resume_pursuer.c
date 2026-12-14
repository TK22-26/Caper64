#include "riders.h"

void resume_pursuer(Pursuer *actor, PursuitState *ride)
{
    if (!ride->pursuit) {
        return;
    }
    if (ride->pursuit == 1) {
        reset_pursuer(actor, ride, 0);
    }
}
