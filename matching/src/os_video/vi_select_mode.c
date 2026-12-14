#include "common.h"
#include "sdk/video.h"

void vi_select_mode(VideoMode *mode)
{
    u32 mask = disable_interrupts();
    gPendingVideo->mode = mode;
    gPendingVideo->state = VIDEO_MODE;
    gPendingVideo->control = gPendingVideo->mode->control;
    restore_interrupts(mask);
}
