#ifndef CAPER_SCREEN_GRAPHICS_H
#define CAPER_SCREEN_GRAPHICS_H

#include "basis.h"

typedef struct {
    u16 width, stride, height;
    u8 format, wrap;
    u8 pixels[0];
} ScreenSprite;

typedef struct {
    Basis projection;
    u32 normalization;
    s32 width, height, left, top;
    s32 aspect, fieldOfView, nearClip, farClip;
    s32 focalX, focalY, tanX, tanY;
} ScreenViewport;

s32 begin_scene_list(void *projection, s32 clear);
void emit_scene_lighting(void *ambient, void *directional, s32 count);
void submit_scene_list(void *context);
void bind_viewport(void *viewport, s32 frame, s32 clear);
void draw_tinted_sprite(ScreenSprite *sprite, s32 x, s32 y, u32 dx, u32 dy,
                        s32 translucent, s32 mode, s32 filter, u8 r, u8 g, u8 b, u8 a);
void draw_background_strips(ScreenSprite *sprite, s32 x, s32 y, s32 width, s32 height,
                            s32 startS, s32 startT, s32 dx, u32 dy);
void draw_horizon(ScreenSprite *horizon, void *viewport);
void show_title_cards(char **cards, u32 count, u32 fadeIn, u32 hold, u32 fadeOut, s32 *skippable);

void initialize_perspective(s32 fieldOfView, s32 aspect, s32 nearClip, s32 farClip,
                            s32 width, s32 height, s32 left, s32 top, void *viewport);
void emit_colored_rectangle(s32 x, s32 y, s32 width, s32 height, u8 r, u8 g, u8 b, u8 a);

extern ScreenViewport gPreviewViewport[], gOverlayViewport[];
extern u8 gBackgroundRed, gBackgroundGreen, gBackgroundBlue;
extern u8 gEnvironmentRed, gEnvironmentGreen, gEnvironmentBlue;
extern void *gAmbientLight;
extern u8 gItemLighting[];
extern s32 gFogStart, gFogEnd;

extern s32 gFadeFramesLeft, gFadeAlphaQ16, gFadeStepQ16;
extern u8 gFadeRed, gFadeGreen, gFadeBlue, gFadeAlpha;

#endif
