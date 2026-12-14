#include "common.h"
#include "sdk/video.h"

void *current_framebuffer(void)
{
    u32 saved = disable_interrupts();
    void *buffer = gCurrentVideo->framebuffer;
    restore_interrupts(saved);
    return buffer;
}
