#include "common.h"
#include "sdk/video.h"

void set_video_blackout(u8 black)
{
    u32 mask = disable_interrupts();

    if (black) {
        PENDING_VIDEO->state |= VIDEO_BLACK;
    } else {
        PENDING_VIDEO->state &= ~VIDEO_BLACK;
    }
    restore_interrupts(mask);
}
