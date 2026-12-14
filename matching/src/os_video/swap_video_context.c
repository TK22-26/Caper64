#include "common.h"
#include "sdk/video.h"
#include "sdk/hardware.h"

void swap_video_context(void)
{
    VideoContext *next = gPendingVideo;
    VideoContext *previous;
    VideoMode *mode = next->mode;
    u32 field = VI_CURRENT & 1;
    u32 origin = guest_physical_address(next->framebuffer) + mode->fields[field].origin;
    u32 horizontal;
    u32 vertical;

    if (next->state & VIDEO_SCALE_X) {
        next->xScale |= mode->scale & ~0xFFF;
    } else {
        next->xScale = mode->scale;
    }
    if (next->state & VIDEO_SCALE_Y) {
        next->yScale = next->yFactor * (mode->fields[field].scale & 0xFFF);
        next->yScale |= mode->fields[field].scale & ~0xFFF;
    } else {
        next->yScale = mode->fields[field].scale;
    }
    horizontal = mode->start;
    vertical = mode->fields[field].start - ((u32)gVerticalOffset << 16) + gVerticalOffset;
    if (next->state & VIDEO_BLACK) {
        horizontal = 0;
    }
    if (next->state & VIDEO_REPEAT_LINE) {
        next->yScale = 0;
        origin = guest_physical_address(next->framebuffer);
    }
    if (next->state & VIDEO_Y_OFFSET) {
        next->yScale = ((u32)next->yOffset << 16) & 0x03FF0000;
        origin = guest_physical_address(next->framebuffer);
    }

    VI_ORIGIN = origin;
    VI_WIDTH = mode->width;
    VI_BURST = mode->burst;
    VI_V_SYNC = mode->sync;
    VI_H_SYNC = mode->hSync;
    VI_LEAP = mode->leap;
    VI_H_START = horizontal;
    VI_V_START = vertical;
    VI_V_BURST = mode->fields[field].burst;
    VI_INTR = mode->fields[field].interrupt;
    VI_X_SCALE = next->xScale;
    VI_Y_SCALE = next->yScale;
    VI_CONTROL = next->control;
    previous = gCurrentVideo;
    gCurrentVideo = next;
    gPendingVideo = previous;
    *gPendingVideo = *gCurrentVideo;
}
