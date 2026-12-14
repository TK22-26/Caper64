#include "common.h"
#include "sdk/video.h"

void vi_queue_framebuffer(void *buffer)
{
    u32 mask = disable_interrupts();
    gPendingVideo->framebuffer = buffer;
    gPendingVideo->state |= VIDEO_BUFFER;
    restore_interrupts(mask);
}
