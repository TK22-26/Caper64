#include "common.h"
#include "sdk/video.h"
#include "sdk/memory.h"

extern VideoContext gVideoContexts[2];
extern VideoMode gDefaultNtscVideoMode;
extern VideoMode gDefaultPalVideoMode;
extern VideoMode gDefaultMpalVideoMode;

void initialize_video_contexts(void)
{
    clear_bytes(gVideoContexts, sizeof(gVideoContexts));
    gCurrentVideo = &gVideoContexts[0];
    gPendingVideo = &gVideoContexts[1];
    gCurrentVideo->retrace = gPendingVideo->retrace = 1;
    gCurrentVideo->framebuffer = gPendingVideo->framebuffer = (void *)0x80000000;
    if (gVideoStandard == VIDEO_PAL) {
        gPendingVideo->mode = &gDefaultPalVideoMode;
    } else if (gVideoStandard == VIDEO_MPAL) {
        gPendingVideo->mode = &gDefaultMpalVideoMode;
    } else {
        gPendingVideo->mode = &gDefaultNtscVideoMode;
    }
    gPendingVideo->state = VIDEO_BLACK;
    gPendingVideo->control = gPendingVideo->mode->control;
    while (VI_CURRENT > 10) {
    }
    VI_CONTROL = 0;
    swap_video_context();
}
