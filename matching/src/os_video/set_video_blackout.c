#include "common.h"
#include "sdk/video.h"

void set_video_blackout(u8 black)
{
    u32 mask = disable_interrupts();

    if (black) {
        gPendingVideo->state |= VIDEO_BLACK;
    } else {
        gPendingVideo->state &= ~VIDEO_BLACK;
    }
    restore_interrupts(mask);
}
