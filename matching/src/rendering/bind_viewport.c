#include "frame_buffers.h"

extern ScreenViewport *gActiveViewport;

void bind_viewport(void *viewport, s32 frame, s32 clear) {
    s16 maxDepth = 511;
    ScreenViewport *view = viewport;

    gActiveViewport = view;
    gRspViewportCursor->scale[0] = view->width * 2;
    gRspViewportCursor->scale[1] = view->height * 2;
    gRspViewportCursor->scale[3] = 0;
    gRspViewportCursor->translate[0] = (view->left * 2 + view->width) * 2;
    gRspViewportCursor->translate[1] = (view->top * 2 + view->height) * 2;
    gRspViewportCursor->translate[3] = 0;
    if (frame) {
        if (clear) {
            gRspViewportCursor->scale[2] = 155;
            gRspViewportCursor->translate[2] = 100;
        } else {
            gRspViewportCursor->scale[2] = 255;
            gRspViewportCursor->translate[2] = maxDepth;
        }
    } else {
        gRspViewportCursor->scale[2] = maxDepth;
        gRspViewportCursor->translate[2] = maxDepth;
    }

    SET_CLIP(view->left, view->top, view->left + view->width, view->top + view->height);
    EMIT(0xDC080008, PHYSICAL(gRspViewportCursor++));
    pack_homogeneous_matrix(&view->projection, gMatrixCursor);
    EMIT(0xDA380007, PHYSICAL(gMatrixCursor));
    EMIT(0xDB0E0000, view->normalization);
    gMatrixCursor++;
    PIPE_SYNC();
}
