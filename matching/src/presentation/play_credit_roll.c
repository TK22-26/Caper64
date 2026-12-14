#include "credits.h"
#include "game_dialogue.h"
#include "scheduler.h"
#include "room_lighting.h"

enum { BUTTON_START = 0x1000 };
enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };
enum { FADE_IN, SCROLL, HOLD, FADE_OUT, CROSSFADE };

extern ScreenFont D_80085E88;
extern RoomBlock D_80086668;
extern RoomTextDirectory *D_800C02CC;
extern ScreenViewport D_800BFDB0[];
extern char D_80093DDC[];
extern s32 D_800BB9D8, D_800B3280;
extern void *D_800BFB80;

s32 poll_audio_transitions(void);
void defer_voice_stop(s32 handle, s32 fade);
void retire_music_buffer(void *data, s32 handle, s32 fade);
void defer_music_start(void *data, s32 *destination);
u64 read_system_time(void);
void music_stop_group(s32 group, s32 fade);
void *resource_load_secondary(void *catalog, const char *name);
void resource_evict_secondary(void *catalog, void *item);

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
    red = D_800B328C;
    green = D_800C02C0;
    blue = D_800B329C;
    D_800B328C = 0;
    D_800C02C0 = 0;
    D_800B329C = 0;
    defer_voice_stop(D_800B3280, 0);
    wait_for_music();
    D_800B3280 = 0;

    music = LOAD_ROOM_BLOCK(D_80086668);
    if (!music) {
        goto restore_color;
    }
    defer_music_start(music, &handle);
    D_80085E88.texture = resource_load_secondary(D_800C0D88, D_80093DDC);
    if (!D_80085E88.texture) {
        goto release_music;
    }
    sprite = resource_load_secondary(D_800C0D88, images[card]);
    if (!sprite) {
        goto release_music;
    }
    text = resolve_text_key(D_800C02CC, key);
    if (!text) {
        goto release_image;
    }

    height = measure_wrapped_height(&D_80085E88, text, clip->width);
    remaining = height * (speed >> 12) / count;
    duration = remaining;
    timer = 20;
    step = 12.8f;
    phase = FADE_IN;
    done = 0;
    alpha = 0.0f;
    top = clip->y + clip->height + D_80085E88.ascent + D_80085E88.descent;
    scroll = top << 12;
    while (receive_message(&D_800C07C8, &message, NO_BLOCK) == -1) {}

    while ((!done) | (pending != 0)) {
        receive_message(&D_800C07C8, &message, BLOCK);
        switch (*(s16 *)message) {
            case RETRACE:
                if (!(frame & 1)) {
                    poll_audio_transitions();
                }
                if (!done) {
                    if (frame & 1) {
                        D_800BAFC0 = D_800BFB50;
                        controller_copy_input(&D_800BFB50);
                        if ((D_800BFB50.buttons & BUTTON_START) &&
                            (!(D_800BAFC0.buttons & BUTTON_START) & (phase == SCROLL))) {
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
                                    resource_evict_secondary(D_800C0D88, previous);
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
                                        sprite = resource_load_secondary(D_800C0D88, images[card]);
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
                                        D_800B2E44 = 12;
                                        D_800BAFE0 = 0;
                                        D_800C0BA2 = 0;
                                        D_800BB16C = 0;
                                        D_800BFB68 = 0;
                                        D_800B2FC4 = 255 << 16;
                                        D_800BB098 = -(255 << 16) / D_800B2E44;
                                    }
                                    done = 1;
                                }
                                break;
                        }
                        if (phase == FADE_OUT) {
                            begin_scene_list(D_800BFDB0, 1);
                        } else {
                            begin_scene_list(D_800BFDB0, 0);
                        }
                        bind_viewport(D_800BFDB0, 0, 0);
                        emit_scene_lighting(&D_800849D0.ambient, D_800849D0.lights, D_800BB9D8);
                        if (phase == CROSSFADE) {
                            DRAW_BACKDROP(previous, 1, 255.0f - alpha);
                            DRAW_BACKDROP(sprite, 1, alpha);
                        } else if (alpha == 255.0f) {
                            DRAW_BACKDROP(sprite, 0, alpha);
                        } else {
                            DRAW_BACKDROP(sprite, 1, alpha);
                        }
                        draw_wrapped_text(&D_80085E88, text, ALIGN_CENTER,
                                          clip->x, top, clip->width, clip,
                                          ink->r, ink->g, ink->b, ink->a);
                        pending++;
                        submit_scene_list(&D_800C07C8);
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
    resource_evict_secondary(D_800C0D88, sprite);

release_music:
    retire_music_buffer(music, handle, 0);
    wait_for_music();
    defer_music_start(D_800BFB80, &D_800B3280);
    poll_audio_transitions();

restore_color:
    D_800B328C = red;
    D_800C02C0 = green;
    D_800B329C = blue;
}
