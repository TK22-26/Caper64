#include "common.h"
#include "sdk/video.h"

void vi_set_vertical_scale(f32 scale)
{
    u32 mask = disable_interrupts();
    PENDING_VIDEO->yFactor = scale;
    PENDING_VIDEO->state |= VIDEO_SCALE_Y;
    restore_interrupts(mask);
}
