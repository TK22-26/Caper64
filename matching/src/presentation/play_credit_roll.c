#include "credits.h"
#include "resources.h"
#include "game_dialogue.h"
#include "scheduler.h"
#include "room_lighting.h"
#include "audio_transition.h"
#include "sdk/timers.h"
#include "sequence/playback.h"

enum { BUTTON_START = 0x1000 };
enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };
enum { FADE_IN, SCROLL, HOLD, FADE_OUT, CROSSFADE };

extern ScreenFont gCreditsFont;
extern RoomBlock gCreditMusicBlock;
extern RoomTextDirectory *gSharedTextDirectory;
extern ScreenViewport gOverlayViewport[];
extern char gCreditRollFontKey[];
extern s32 gSceneLightCount, gSongHandle;
extern void *gSongData;

#define CLOCK_MICROSECONDS() ((read_system_time() * 64) / 3000)

static inline void wait_for_music(void) {
    u32 nextCheck;

    while (poll_audio_transitions()) {
        nextCheck = CLOCK_MICROSECONDS() + 30000;
        while (CLOCK_MICROSECONDS() < nextCheck) {}
    }
}

#define FADE_STEP() { \
    alpha += step; \
    if (alpha > 255.0f) { \
        alpha = 255.0f; \
    } \
    if (alpha < 0.0f) { \
        alpha = 0.0f; \
    } \
}

#define DRAW_BACKDROP(image, translucent, opacity) \
    draw_tinted_sprite(image, (480 - sprite->width) / 2, (240 - sprite->height) / 2, \
                       1024, 1024, translucent, 0, 0, shade->r, shade->g, shade->b, (u8)(opacity))

void play_credit_roll(char **images, u32 count, const char *key, TextClip *clip,
                      CreditColor *ink, CreditColor *shade, u32 speed, s32 fadeOut) {
    s32 handle;
    void *message;
    s32 pending = 0;
    u32 card = 0;
    ScreenSprite *sprite, *previous;
    const char *text;
    s32 frame = 0;
    u32 duration, remaining;
    s32 scroll, height, top;
    u8 red, green, blue;
    void *music;
    s32 timer;
    u32 phase;
    s32 done;
    f32 alpha, step;

    previous = NULL;
    red = gBackgroundRed;
    green = gBackgroundGreen;
    blue = gBackgroundBlue;
    gBackgroundRed = 0;
    gBackgroundGreen = 0;
    gBackgroundBlue = 0;
    defer_voice_stop(gSongHandle, 0);
    wait_for_music();
    gSongHandle = 0;

    music = LOAD_ROOM_BLOCK(gCreditMusicBlock);
    if (!music) {
        goto restore_color;
    }
    defer_music_start(music, &handle);
    gCreditsFont.texture = resource_load_secondary(gResourceCatalog, gCreditRollFontKey);
    if (!gCreditsFont.texture) {
        goto release_music;
    }
    sprite = resource_load_secondary(gResourceCatalog, images[card]);
    if (!sprite) {
        goto release_music;
    }
    text = resolve_text_key(gSharedTextDirectory, key);
    if (!text) {
        goto release_image;
    }

    height = measure_wrapped_height(&gCreditsFont, text, clip->width);
    remaining = height * (speed >> 12) / count;
    duration = remaining;
    timer = 20;
    step = 12.8f;
    phase = FADE_IN;
    done = 0;
    alpha = 0.0f;
    top = clip->y + clip->height + gCreditsFont.ascent + gCreditsFont.descent;
    scroll = top << 12;
    while (receive_message(&gFrameQueue, &message, NO_BLOCK) == -1) {}

    while ((!done) | (pending != 0)) {
        receive_message(&gFrameQueue, &message, BLOCK);
        switch (*(s16 *)message) {
            case RETRACE:
                if (!(frame & 1)) {
                    poll_audio_transitions();
                }
                if (!done) {
                    if (frame & 1) {
                        gPrevPad = gPad;
                        controller_copy_input(&gPad);
                        if ((gPad.buttons & BUTTON_START) &&
                            (!(gPrevPad.buttons & BUTTON_START) & (phase == SCROLL))) {
                            phase = HOLD;
                            timer = 10;
                            alpha = 255.0f;
                        }
                    }
                    if ((!done) & (pending < 2)) {
                        switch (phase) {
                            case FADE_IN:
                                FADE_STEP();
                                if (timer-- == 0) {
                                    alpha = 255.0f;
                                    phase = SCROLL;
                                }
                                break;
                            case CROSSFADE:
                                FADE_STEP();
                                if (timer-- == 0) {
                                    alpha = 255.0f;
                                    phase = SCROLL;
                                    resource_evict_secondary(gResourceCatalog, previous);
                                }
                                /* Text keeps scrolling during the transition. */
                                /* fall through */
                            case SCROLL:
                                if (remaining) {
                                    remaining--;
                                } else {
                                    remaining = duration;
                                    if (card < count - 1) {
                                        previous = sprite;
                                        card++;
                                        sprite = resource_load_secondary(gResourceCatalog, images[card]);
                                        if (sprite) {
                                            timer = 20;
                                            step = 12.8f;
                                            alpha = 0.0f;
                                            phase = CROSSFADE;
                                        } else {
                                            sprite = previous;
                                        }
                                    }
                                }
                                scroll -= speed;
                                top = scroll / 4096;
                                if (height - clip->height + top < 0) {
                                    phase = HOLD;
                                    timer = 10;
                                }
                                break;
                            case HOLD:
                                if (timer-- == 0) {
                                    if (fadeOut) {
                                        phase = FADE_OUT;
                                        step = -16.0f;
                                        timer = 16;
                                    } else {
                                        done = 1;
                                    }
                                }
                                break;
                            case FADE_OUT:
                                FADE_STEP();
                                ink->a = alpha;
                                if (timer-- == 0) {
                                    if (fadeOut) {
                                        gFadeFramesLeft = 12;
                                        gFadeRed = 0;
                                        gFadeGreen = 0;
                                        gFadeBlue = 0;
                                        gFadeAlpha = 0;
                                        gFadeAlphaQ16 = 255 << 16;
                                        gFadeStepQ16 = -(255 << 16) / gFadeFramesLeft;
                                    }
                                    done = 1;
                                }
                                break;
                        }
                        if (phase == FADE_OUT) {
                            begin_scene_list(gOverlayViewport, 1);
                        } else {
                            begin_scene_list(gOverlayViewport, 0);
                        }
                        bind_viewport(gOverlayViewport, 0, 0);
                        emit_scene_lighting(&gSceneLighting.ambient, gSceneLighting.lights, gSceneLightCount);
                        if (phase == CROSSFADE) {
                            DRAW_BACKDROP(previous, 1, 255.0f - alpha);
                            DRAW_BACKDROP(sprite, 1, alpha);
                        } else if (alpha == 255.0f) {
                            DRAW_BACKDROP(sprite, 0, alpha);
                        } else {
                            DRAW_BACKDROP(sprite, 1, alpha);
                        }
                        draw_wrapped_text(&gCreditsFont, text, ALIGN_CENTER,
                                          clip->x, top, clip->width, clip,
                                          ink->r, ink->g, ink->b, ink->a);
                        pending++;
                        submit_scene_list(&gFrameQueue);
                    }
                }
                frame++;
                break;
            case FRAME_DONE:
                pending--;
                break;
            case PRE_NMI:
                music_stop_group(3, 0);
                pending += 3;
                done = 1;
                break;
        }
    }

release_image:
    resource_evict_secondary(gResourceCatalog, sprite);

release_music:
    retire_music_buffer(music, handle, 0);
    wait_for_music();
    defer_music_start(gSongData, &gSongHandle);
    poll_audio_transitions();

restore_color:
    gBackgroundRed = red;
    gBackgroundGreen = green;
    gBackgroundBlue = blue;
}
