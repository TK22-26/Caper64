#include "riders.h"

extern RoomTextDirectory *gEpisodePaths;

s32 start_chase_course(RoomActor *actor, s32 mode) {
    s32 started = 0;

    (void)actor;
    gChaseCourse = (mode & 0x7F) == 0 ? &gChaseCourse0 : &gChaseCourse1;
    gChaseFinished = 0;
    gChaseSpline = resolve_text_key(gEpisodePaths, gChaseCourse->path);
    if (gChaseSpline && configure_chase_camera()) {
        gRider = spawn_rider();
        if (gRider) {
            gPursuer = NULL;
            if (!(mode & 0x80)) {
                gPursuer = spawn_pursuer();
            }
            gHudMode = 4;
            started = 1;
        }
    }
    return started;
}
