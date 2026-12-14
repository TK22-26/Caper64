#ifndef CAPER_SCREEN_PERSPECTIVE_H
#define CAPER_SCREEN_PERSPECTIVE_H

#include "screen_graphics.h"
#include "trig_table.h"

extern s32 perspective_q12(Basis *projection, s32 fieldOfView, s32 aspect, s32 nearClip, s32 farClip);

static inline void update_projection(ScreenViewport *view) {
    /* Each projection caller reserves eight unused bytes between the call area and saved s0. */
    u8 reserved[8];
    s32 halfAngle = (view->fieldOfView & 0xFFE) >> 1;
    s32 cotangent = (gSinCosTableQ12[halfAngle].cosine << 12) / gSinCosTableQ12[halfAngle].sine;
    s32 horizontal = (cotangent << 12) / view->aspect;

    (void)reserved;

    view->focalY = (cotangent * (view->height >> 1)) >> 12;
    view->focalX = (horizontal * (view->width >> 1)) >> 12;
    view->tanY = (view->height << 11) / view->focalY;
    view->tanX = (view->width << 11) / view->focalX;
    view->normalization = (u16)perspective_q12(&view->projection, view->fieldOfView, view->aspect,
                                               view->nearClip, view->farClip);
}

#endif
