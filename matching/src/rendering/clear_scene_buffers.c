#include "frame_buffers.h"

void clear_scene_buffers(ScreenViewport *view, s32 clear) {
    s32 bottom, top;

    CYCLE_TYPE(3);
    RENDER_MODE(0);
    /* Clear the full depth image before switching back to the color buffer. */
    EMIT(0xFF100000 | (480 - 1), 0x400);
    FILL_COLOR(0xFFFC);
    FILL_RECT(0, 0, 479, 239);
    PIPE_SYNC();
    EMIT(0xFF100000 | (480 - 1), PHYSICAL(gColorFrameBuffers[gFrameBufferIndex]));
    if (clear) {
        bottom = view->top;
        if (bottom) {
            FILL_COLOR(1);
            FILL_RECT(0, 0, 479, bottom - 1);
            PIPE_SYNC();
        }
        /* Retail uses the left offset in both bottom-edge calculations. */
        top = view->left + view->height;
        bottom = 240;
        if (top != bottom) {
            FILL_COLOR(1);
            FILL_RECT(0, top, 479, bottom - 1);
            PIPE_SYNC();
        }
        top = view->top;
        bottom = view->left + view->height;
        FILL_COLOR(((gBackgroundRed << 8) & 0xF800) | ((gBackgroundGreen << 3) & 0x7C0) |
                   ((gBackgroundBlue >> 2) & 0x3E) | 1);
        FILL_RECT(0, top, 479, bottom - 1);
    }
    PIPE_SYNC();
}
