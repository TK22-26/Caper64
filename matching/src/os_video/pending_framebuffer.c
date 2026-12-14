#include "common.h"
#include "sdk/video.h"

void *pending_framebuffer(void)
{
    u32 saved = disable_interrupts();
    void *buffer = PENDING_VIDEO->framebuffer;
    restore_interrupts(saved);
    return buffer;
}
