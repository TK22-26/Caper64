#include "common.h"
#include "sdk/video.h"

void *current_framebuffer(void)
{
    u32 saved = disable_interrupts();
    void *buffer = CURRENT_VIDEO->framebuffer;
    restore_interrupts(saved);
    return buffer;
}
