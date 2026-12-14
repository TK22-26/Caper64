#include "common.h"
#include "sdk/video.h"

void vi_select_mode(VideoMode *mode)
{
    u32 mask = disable_interrupts();
    PENDING_VIDEO->mode = mode;
    PENDING_VIDEO->state = VIDEO_MODE;
    PENDING_VIDEO->control = PENDING_VIDEO->mode->control;
    restore_interrupts(mask);
}
