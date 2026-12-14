#include "common.h"
#include "sdk/video.h"

extern VideoContext D_80091C60[2];
extern VideoMode D_80091CD0;
extern VideoMode D_80091D20;
extern VideoMode D_80091D70;

void clear_bytes(void *buffer, s32 count);

void initialize_video_contexts(void)
{
    clear_bytes(D_80091C60, sizeof(D_80091C60));
    CURRENT_VIDEO = &D_80091C60[0];
    PENDING_VIDEO = &D_80091C60[1];
    CURRENT_VIDEO->retrace = PENDING_VIDEO->retrace = 1;
    CURRENT_VIDEO->framebuffer = PENDING_VIDEO->framebuffer = (void *)0x80000000;
    if (VIDEO_STANDARD == VIDEO_PAL) {
        PENDING_VIDEO->mode = &D_80091D20;
    } else if (VIDEO_STANDARD == VIDEO_MPAL) {
        PENDING_VIDEO->mode = &D_80091D70;
    } else {
        PENDING_VIDEO->mode = &D_80091CD0;
    }
    PENDING_VIDEO->state = VIDEO_BLACK;
    PENDING_VIDEO->control = PENDING_VIDEO->mode->control;
    while (VI_CURRENT > 10) {
    }
    VI_CONTROL = 0;
    swap_video_context();
}
