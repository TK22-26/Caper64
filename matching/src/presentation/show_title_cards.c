#include "game_dialogue.h"
#include "resources.h"
#include "scheduler.h"
#include "screen_graphics.h"
#include "audio_transition.h"
#include "sequence/playback.h"

enum { BUTTON_START = 0x1000, BUTTON_B = 0x4000, BUTTON_A = 0x8000 };
enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };
enum { FADE_IN, HOLD, FADE_OUT };

extern u8 gSceneLighting[], gOverlayViewport[];
extern u8 gBackgroundRed, gBackgroundGreen, gBackgroundBlue;
extern s32 gSceneLightCount;

void show_title_cards(char **cards, u32 count, u32 fadeIn, u32 hold, u32 fadeOut, s32 *skippable) {
    void *message;
    s32 pending = 0;
    u32 card = 0;
    s32 frame = 0;
    ScreenSprite *sprite;
    u32 timer;
    u32 phase;
    s32 done;
    f32 alpha, step;

    gBackgroundRed = 0;
    gBackgroundGreen = 0;
    gBackgroundBlue = 0;
    sprite = resource_load_secondary(gResourceCatalog, cards[card]);
    if (sprite == NULL) {
        return;
    }
    if (!fadeIn) {
        fadeIn++;
    }
    if (!hold) {
        hold++;
    }
    if (!fadeOut) {
        fadeOut++;
    }
    timer = fadeIn;
    step = 256.0 / (f32)fadeIn;
    alpha = 0.0f;
    phase = FADE_IN;
    done = 0;
    while (receive_message(&gFrameQueue, &message, NO_BLOCK) == -1) {}

    while (!done || pending) {
        receive_message(&gFrameQueue, &message, BLOCK);
        switch (*(s16 *)message) {
            case RETRACE:
                if (!done && !(frame & 1)) {
                    poll_audio_transitions();
                    gPrevPad = gPad;
                    controller_copy_input(&gPad);
                    if ((!skippable || skippable[card]) &&
                        (((gPad.buttons & BUTTON_START) && !(gPrevPad.buttons & BUTTON_START)) ||
                         ((gPad.buttons & BUTTON_A) && !(gPrevPad.buttons & BUTTON_A)) ||
                         ((gPad.buttons & BUTTON_B) && !(gPrevPad.buttons & BUTTON_B)))) {
                        timer = fadeOut;
                        if (phase == FADE_OUT) {
                            alpha = 0.0f;
                            timer = 1;
                        } else {
                            step = -alpha / (f32)timer;
                            phase = FADE_OUT;
                        }
                    }
                    if (!pending) {
                        begin_scene_list(gOverlayViewport, 1);
                        emit_scene_lighting(gSceneLighting, gSceneLighting + 8, gSceneLightCount);
                        draw_tinted_sprite(sprite, (480 - sprite->width) / 2, (240 - sprite->height) / 2,
                                           1024, 1024, 0, 0, 0, 255, 255, 255, (u8)alpha);
                        pending++;
                        submit_scene_list(&gFrameQueue);
                    }
                    alpha += step;
                    if (alpha > 255.0f) {
                        alpha = 255.0f;
                    }
                    if (alpha < 0.0f) {
                        alpha = 0.0f;
                    }
                    /* Each fade includes the last frame at zero time. */
                    if (timer-- < 1) {
                        switch (phase) {
                            case FADE_IN:
                                timer = hold;
                                step = 0.0f;
                                alpha = 255.0f;
                                phase++;
                                break;
                            case HOLD:
                                timer = fadeOut;
                                step = -256.0 / (f32)timer;
                                alpha = 255.0f;
                                phase = FADE_OUT;
                                break;
                            case FADE_OUT:
                                card++;
                                if (card < count) {
                                    resource_evict_secondary(gResourceCatalog, sprite);
                                    sprite = resource_load_secondary(gResourceCatalog, cards[card]);
                                    if (sprite) {
                                        timer = fadeIn;
                                        step = 256.0 / (f32)fadeIn;
                                        phase = FADE_IN;
                                    } else {
                                        done = 1;
                                    }
                                } else {
                                    done = 1;
                                }
                                break;
                        }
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
    if (sprite != NULL) {
        resource_evict_secondary(gResourceCatalog, sprite);
    }
}
