#include "game_dialogue.h"
#include "display_list.h"

extern ScreenFont D_80085E88;
extern ScreenViewport D_800B3318[], D_800BFDB0[];
extern ScreenSprite *D_800948A8, *D_800948B0[], *D_800BB9E4;
extern Basis D_80094868;
extern u8 D_80084A48[];
extern char D_800930A8[], D_800930B4[], D_800930C0[];
extern u32 D_80086C28;
extern s32 D_80086C2C, D_800BAFF0, D_800C15C8, D_800C02D0;
extern s32 D_800B2FCC, D_800BAF78, D_800BBA10, D_800BFB98;
extern TextAlign D_800BFB8C;
extern void *D_800B3284;
extern const char *D_800B5878;
extern u8 D_800C15D0, D_800BAFEC, D_800BB0B1;
extern u8 D_800B5954, D_800C0958, D_800C08C0, D_800C06B0;
extern u8 D_800BB6F8, D_800BB0A4, D_800B2FF4, D_800BB0F0;
extern u8 D_800B7968, D_800C0BA1, D_800B5871, D_800B5870;

void resource_identity_matrix(Basis *matrix);
void set_scene_view(Basis *matrix);
void object_reset_depth_buckets(void);
void object_sort_list_b(void);
s32 draw_sorted_objects(void);
s32 format_to_string(char *destination, const char *format, ...);
void emit_colored_rectangle(s32 x, s32 y, s32 width, s32 height, u8 r, u8 g, u8 b, u8 a);
void emit_rectangle_bounds(TextClip *rect, u8 r, u8 g, u8 b, u8 a);
u32 text_line_width(ScreenFont *font, const char *text);
void draw_font_line(ScreenFont *font, s32 x, s32 y, const char *text,
                    u8 r, u8 g, u8 b, u8 a);

enum { COURAGE_VISIBLE, COURAGE_FADING, COURAGE_HIDDEN };

#define MAGNITUDE(x) ((x) < 0 ? -(x) : (x))
#define PULSE(value, step, low, high) { \
    if (step) { \
        if (value > high) { \
            step = -MAGNITUDE(step); \
        } \
        if (value < low) { \
            step = MAGNITUDE(step); \
        } \
        value += step * ((16 - D_800BAFF4 * 2) >> 1); \
    } \
}

#define LINE_HEIGHT (D_80085704.ascent + D_80085704.descent)
#define LINE_WORD(i, field) D_800BB4F8[((i) + D_800C0E14) * LINE_WORDS + (field)]

#define DRAW_PAGE_MARKER(sprite, mode) do { \
    draw_tinted_sprite(sprite, D_800B3868 + (D_800B2FF8 - (sprite)->width) / 2, \
                       D_800BB9B8 + D_800BFB90 - ((sprite)->height + ((sprite)->height >> 3)), \
                       1024, 1024, 0, mode, 0, D_800B7968, D_800C0BA1, D_800B5871, D_800B5870); \
} while (0)

void draw_game_hud(s32 frame) {
    TextClip gauge;
    char timer[8];
    TextClip message, panel;
    /* On both cartridges the panel ends at sp + 0x50 and saved s0 is at +0x78.
     * The unused local space and compiler spill area keep those offsets intact. */
    u8 reserved[32];
    s32 i, lines, y, mode;
    f32 scale;
    const char *text;

    (void)reserved;
    if (D_800BB4C8) {
        s32 opacity;
        if (D_800C02D0 & 16) {
            opacity = (D_800C02D0 & 15) * 8 + 80;
        } else {
            opacity = 200 - (D_800C02D0 & 15) * 8;
        }
        draw_font_line(&D_80085E88, (s32)(480 - text_line_width(&D_80085E88, D_800930A8)) / 2,
                       128, D_800930A8, 240, 240, 240, opacity);
    }

    /* Fade the screen before drawing the HUD objects and their text. */
    if (D_800B2E44) {
        D_800B2E44--;
        D_800B2FC4 += D_800BB098;
        D_800BFB68 = D_800B2FC4 / 65536;
    }
    if (D_800BFB68) {
        emit_colored_rectangle(0, 0, 480, 240, D_800BAFE0, D_800C0BA2, D_800BB16C, D_800BFB68);
    }

    EMIT(0xDB080000, 0x3200CF00);
    bind_viewport(D_800B3318, frame, 0);
    emit_scene_lighting(D_80084A48, D_80084A48 + 8, 2);
    EMIT(0xFB000000, 0xE0E0E0FF);
    resource_identity_matrix(&D_80094868);
    set_scene_view(&D_80094868);
    object_reset_depth_buckets();
    object_sort_list_b();
    draw_sorted_objects();
    EMIT(0xFB000000, ((u32)D_800C15D0 << 24) | (D_800BAFEC << 16) | (D_800BB0B1 << 8) | 255);
    bind_viewport(D_800BFDB0, frame, 0);

    /* The courage gauge drops out while a dialogue box is visible. */
    switch ((u32)D_80086C2C) {
        case COURAGE_VISIBLE:
            if (D_800BAFF0) {
                if (!D_800C15C8) {
                    D_80086C2C = COURAGE_FADING;
                } else {
                    D_80086C2C = COURAGE_HIDDEN;
                }
            } else if (D_800BB014 == 3) {
                D_80086C2C = COURAGE_HIDDEN;
            }
            break;
        case COURAGE_FADING:
            if (D_800BAFF0) {
                if (D_800C15C8) {
                    D_80086C2C = COURAGE_HIDDEN;
                }
            } else if (!D_800BFB68 && !D_800B2E44) {
                D_80086C2C = COURAGE_VISIBLE;
            }
            break;
        case COURAGE_HIDDEN:
            if (!D_800BAFF0 && D_800BB014 != 3) {
                D_80086C2C = COURAGE_FADING;
            }
            break;
    }

    if (D_80086C28 < D_800BAFF4 * 8u) {
        D_80086C28++;
    } else if (D_80086C28 > D_800BAFF4 * 8u) {
        D_80086C28--;
    }
    PULSE(D_800BAFFC, D_800BB024, D_800C0BA0, D_800BBA6C);
    PULSE(D_800BBA15, D_800BBA1C, D_800B3398, D_800C0E18);
    PULSE(D_800C0E08, D_800C0DEC, D_800BAFBC, D_800B31B0);
    PULSE(D_800B5872, D_800BFB84, D_800BB0B0, D_800C08C1);

    gauge.x = 38;
    gauge.y = 83;
    gauge.width = D_80086C28 + 1;
    gauge.height = 4;
    switch ((u32)D_80086C2C) {
        case COURAGE_VISIBLE:
            draw_tinted_sprite(D_800948B0[D_800BAFF4], 34, 16, 1024, 1024, 0, 1, 0, 255, 255, 255, 255);
            emit_rectangle_bounds(&gauge, D_800BAFFC, D_800BBA15, D_800C0E08, D_800B5872);
            draw_tinted_sprite(D_800948A8, 34, 80, 1024, 1024, 0, 1, 0,
                               D_800B5954, D_800C0958, D_800C08C0, D_800C06B0);
            break;
        case COURAGE_FADING:
            draw_tinted_sprite(D_800948B0[D_800BAFF4], 34, 16, 1024, 1024, 1, 1, 0,
                               255, 255, 255, 255 - D_800BFB68);
            emit_rectangle_bounds(&gauge, D_800BAFFC, D_800BBA15, D_800C0E08, 255 - D_800BFB68);
            draw_tinted_sprite(D_800948A8, 34, 80, 1024, 1024, 1, 1, 0,
                               D_800B5954, D_800C0958, D_800C08C0, 255 - D_800BFB68);
            break;
        case COURAGE_HIDDEN:
            break;
    }

    switch ((u32)D_800BB014) {
        case 0:
            break;
        case 1:
            if (D_800BAF78) {
                draw_font_line(&D_80085704, (480 - text_line_width(&D_80085704, D_800930B4)) / 2,
                               110, D_800930B4, 196, 196, 196, 255);
            }
            format_to_string(timer, D_800930C0, D_800BBA10 / 30);
            draw_font_line(&D_80085704, (480 - text_line_width(&D_80085704, timer)) / 2,
                           35, timer, 196, 196, 196, 255);
            break;
        case 2:
            message.x = 70;
            message.y = 145;
            message.width = 340;
            text = resolve_text_key(D_800B3284, D_800B5878);
            if (text) {
                message.height = measure_wrapped_height(&D_80085704, text, message.width);
                panel.x = message.x - 4;
                panel.y = message.y - 4;
                panel.width = message.width + 8;
                panel.height = message.height + 8;
                emit_rectangle_bounds(&panel, 0, 0, 112, 160);
                draw_wrapped_text(&D_80085704, text, ALIGN_CENTER, message.x,
                                  message.y + D_80085704.ascent, message.width, &message,
                                  196, 196, 196, 255);
            }
            break;
        case 3:
            /* The last page shrinks to the number of lines still visible. */
            lines = D_800C0268 - D_800C0E14;
            if (lines > D_800BB9D4) {
                lines = D_800BB9D4;
            }
            if (D_800C0E14 + lines >= D_800C0268) {
                D_800BFB90 = lines * LINE_HEIGHT + 2 * D_800BB01C;
                D_800BFB90 += D_800BAFD8->height + (D_800BAFD8->height >> 2);
            } else {
                D_800BFB90 = D_800C2BD8;
                if (D_800BB9D4 >= D_800C0268) {
                    D_800BFB90 = D_800C0268 * LINE_HEIGHT + 2 * D_800BB01C;
                }
                D_800BFB90 += D_800BAFD8->height + (D_800BAFD8->height >> 2);
            }
            scale = D_800BFB90 / 55.0f;
            D_800BAFDC = D_800BB9B8 - (s32)(2.0f * scale);
            scale = 1.0f / scale;
            D_800BB9DC = (s32)(scale * 1024.0f);
            mode = 1;
            draw_tinted_sprite(D_800C06B8, D_800BFB24, D_800BAFDC, D_800BFB74, D_800BB9DC,
                               1, mode, 1, D_800BB6F8, D_800BB0A4, D_800B2FF4, D_800BB0F0);
            if (D_800BB9E4 != NULL) {
                draw_tinted_sprite(D_800BB9E4, D_800BFB98, D_800B2FCC, 1024, 1024,
                                   0, mode, 0, 255, 255, 255, 255);
            }
            lines = D_800C0268 - D_800C0E14;
            if (lines > D_800BB9D4) {
                lines = D_800BB9D4;
            }
            if (D_800C0E14 + lines >= D_800C0268) {
                DRAW_PAGE_MARKER(D_800BAF7C, mode);
            } else {
                DRAW_PAGE_MARKER(D_800BAFD8, mode);
            }

            y = D_800BB9B8 + D_800BB01C + D_80085704.ascent;
            for (i = 0; i < lines; i++) {
                draw_text_line(&D_80085704, D_800BB4F0 + LINE_WORD(i, LINE_OFFSET),
                               LINE_WORD(i, LINE_LENGTH), D_800BFB8C, D_800B3868 + D_800BB01C, y,
                               D_800B2FF8 - 2 * D_800BB01C, D_800BFB90 - 2 * D_800BB01C,
                               D_800B7968, D_800C0BA1, D_800B5871, D_800B5870);
                y += LINE_HEIGHT;
            }
            break;
        case 4:
            break;
    }
}
