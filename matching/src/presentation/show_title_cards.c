#include "game_dialogue.h"
#include "scheduler.h"
#include "screen_graphics.h"

enum { BUTTON_START = 0x1000, BUTTON_B = 0x4000, BUTTON_A = 0x8000 };
enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };
enum { FADE_IN, HOLD, FADE_OUT };

extern u8 D_800849D0[], D_800BFDB0[];
extern u8 D_800B328C, D_800C02C0, D_800B329C;
extern s32 D_800BB9D8;
extern s32 poll_audio_transitions(void);
extern void music_stop_group(s32 group, s32 fade);
extern void *resource_load_secondary(void *catalog, const char *name);
extern void resource_evict_secondary(void *catalog, void *item);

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

    D_800B328C = 0;
    D_800C02C0 = 0;
    D_800B329C = 0;
    sprite = resource_load_secondary(D_800C0D88, cards[card]);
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
    while (receive_message(&D_800C07C8, &message, NO_BLOCK) == -1) {}

    while (!done || pending) {
        receive_message(&D_800C07C8, &message, BLOCK);
        switch (*(s16 *)message) {
            case RETRACE:
                if (!done && !(frame & 1)) {
                    poll_audio_transitions();
                    D_800BAFC0 = D_800BFB50;
                    controller_copy_input(&D_800BFB50);
                    if ((!skippable || skippable[card]) &&
                        (((D_800BFB50.buttons & BUTTON_START) && !(D_800BAFC0.buttons & BUTTON_START)) ||
                         ((D_800BFB50.buttons & BUTTON_A) && !(D_800BAFC0.buttons & BUTTON_A)) ||
                         ((D_800BFB50.buttons & BUTTON_B) && !(D_800BAFC0.buttons & BUTTON_B)))) {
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
                        begin_scene_list(D_800BFDB0, 1);
                        emit_scene_lighting(D_800849D0, D_800849D0 + 8, D_800BB9D8);
                        draw_tinted_sprite(sprite, (480 - sprite->width) / 2, (240 - sprite->height) / 2,
                                           1024, 1024, 0, 0, 0, 255, 255, 255, (u8)alpha);
                        pending++;
                        submit_scene_list(&D_800C07C8);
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
                                    resource_evict_secondary(D_800C0D88, sprite);
                                    sprite = resource_load_secondary(D_800C0D88, cards[card]);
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
        resource_evict_secondary(D_800C0D88, sprite);
    }
}
