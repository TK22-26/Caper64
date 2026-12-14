#include "riders.h"

void advance_chase_camera(Rider *rider, RideState *ride) {
    if (advance_spline_cursor(&gChaseCameraPath)) {
        if (gPursuer != NULL) {
            gPursuer->state.pursuit = 2;
        }
        if (ride->state != 3) {
            begin_chase_fade(rider, ride);
        }
        gChaseFinished = 1;
    } else {
        aim_chase_camera(rider, ride);
    }
}
