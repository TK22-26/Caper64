#include "screen_perspective.h"

void initialize_perspective(s32 fieldOfView, s32 aspect, s32 nearClip, s32 farClip,
                            s32 width, s32 height, s32 left, s32 top, void *viewport) {
    ScreenViewport *view = viewport;

    view->fieldOfView = fieldOfView;
    view->aspect = aspect;
    view->nearClip = nearClip;
    view->farClip = farClip;
    view->width = width;
    view->height = height;
    view->left = left;
    view->top = top;
    update_projection(view);
}
