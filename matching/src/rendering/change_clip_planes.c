#include "screen_perspective.h"

void change_clip_planes(s32 fieldOfView, s32 nearClip, s32 farClip, void *viewport) {
    ScreenViewport *view = viewport;

    view->fieldOfView = fieldOfView;
    view->nearClip = nearClip;
    view->farClip = farClip;
    update_projection(view);
}
