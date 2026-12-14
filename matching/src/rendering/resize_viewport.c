#include "screen_perspective.h"

void resize_viewport(s32 width, s32 height, s32 left, s32 top, void *viewport) {
    ScreenViewport *view = viewport;

    view->width = width;
    view->height = height;
    view->left = left;
    view->top = top;
    update_projection(view);
}
