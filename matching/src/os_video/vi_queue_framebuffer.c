#include "common.h"
#include "sdk/video.h"

void vi_queue_framebuffer(void *buffer)
{
    u32 mask = disable_interrupts();
    PENDING_VIDEO->framebuffer = buffer;
    PENDING_VIDEO->state |= VIDEO_BUFFER;
    restore_interrupts(mask);
}
