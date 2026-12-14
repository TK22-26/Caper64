#include "frame_buffers.h"

extern ScreenViewport *D_800C0DE8;
extern void pack_homogeneous_matrix(Basis *source, RspMatrix *matrix);

void bind_viewport(void *viewport, s32 frame, s32 clear) {
    s16 maxDepth = 511;
    ScreenViewport *view = viewport;

    D_800C0DE8 = view;
    D_800AE410->scale[0] = view->width * 2;
    D_800AE410->scale[1] = view->height * 2;
    D_800AE410->scale[3] = 0;
    D_800AE410->translate[0] = (view->left * 2 + view->width) * 2;
    D_800AE410->translate[1] = (view->top * 2 + view->height) * 2;
    D_800AE410->translate[3] = 0;
    if (frame) {
        if (clear) {
            D_800AE410->scale[2] = 155;
            D_800AE410->translate[2] = 100;
        } else {
            D_800AE410->scale[2] = 255;
            D_800AE410->translate[2] = maxDepth;
        }
    } else {
        D_800AE410->scale[2] = maxDepth;
        D_800AE410->translate[2] = maxDepth;
    }

    SET_CLIP(view->left, view->top, view->left + view->width, view->top + view->height);
    EMIT(0xDC080008, PHYSICAL(D_800AE410++));
    pack_homogeneous_matrix(&view->projection, D_800BBA20);
    EMIT(0xDA380007, PHYSICAL(D_800BBA20));
    EMIT(0xDB0E0000, view->normalization);
    D_800BBA20++;
    PIPE_SYNC();
}
