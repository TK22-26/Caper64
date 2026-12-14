#include "room_pak.h"
#include "screen_graphics.h"
#include "screen_text.h"
#include "scheduler.h"

enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };

typedef struct {
    s32 id, changed, initial, cancel;
    u32 buttons, disabled;
    const char *message[6];
    const char *choices[4];
} PakDialog;

typedef struct {
    char text[4];
} ChoiceMarker;

extern PakDialog D_80087310[];
extern ScreenFont D_8008660C;
extern const char D_80087218[], D_8008723C[], D_80087254[], D_800872F8[];
extern const ChoiceMarker D_80093CD0;
extern const char D_80093CD4[], D_80093CE8[];
extern ScreenViewport D_800BFDB0[];

void emit_rectangle_bounds(TextClip *rect, u8 r, u8 g, u8 b, u8 a);
void music_stop_group(s32 group, s32 fade);
u32 text_line_width(ScreenFont *font, const char *text);
void set_video_blackout(u8 black);
void scheduler_request_reset(SceneScheduler *scheduler);

#define ENABLED(index) (dialog->choices[(index)] && !(dialog->disabled & (1u << (index))))
#define PRESSED(button) ((D_800BFB50.buttons & (button)) && !(D_800BAFC0.buttons & (button)))
#define CHOICE_LABEL(index) { \
    caption = dialog->choices[(index)]; \
    if (D_80095284 && (caption == D_80087218 || caption == D_8008723C || caption == D_80087254)) { \
        caption = D_800872F8; \
    } \
}

const char *show_pak_dialog(s32 id, s32 monitor)
{
    s16 *message;
    const char *result = NULL;
    PakDialog *dialog;
    const char *caption;
    s32 i, cursor, choiceIndex, column, y, width;
    /* With monitoring off, both values start at zero. With it on, each
     * retrace assigns status before comparing it with the initial reading. */
    s32 initial, status;
    /* The width accumulator becomes the label alpha in the drawing pass. */
    s32 red, green, blue, widthOrAlpha;

    for (i = 0;; i++) {
        if (D_80087310[i].id == id) {
            dialog = &D_80087310[i];
            cursor = dialog->initial;
            choiceIndex = cursor;
            while (!ENABLED(cursor)) {
                if (++cursor >= 4) {
                    cursor = 0;
                }
                if (cursor == choiceIndex) {
                    break;
                }
            }
            break;
        }
    }
    if (monitor) {
        initial = initialize_pak_status();
        if (!initial) {
            initial = poll_pak_status();
        }
    } else {
        initial = 0;
        status = 0;
    }

    D_80086EC4 = 0;
    set_video_blackout(1);
    scheduler_request_reset(&D_800C0E20);
    while (receive_message(&D_800C07C8, (void **)&message, 0) == -1) {}
    while (!result || D_80086EC4 > 0) {
        receive_message(&D_800C07C8, (void **)&message, 1);
        switch (*message) {
        case RETRACE:
            if (D_800C02D0 & 1) {
                if (controller_detect_accessory(0, 1)) {
                    D_800BAFC0 = D_800BFB50;
                    controller_copy_input(&D_800BFB50);
                    if (!result) {
                        if (monitor) {
                            if ((D_800C02D0 & 3) == 3) {
                                status = poll_pak_status();
                            } else {
                                status = initial;
                            }
                        }
                        if (status != initial) {
                            if (D_80086EBC == 1) {
                                refresh_pak_directory();
                            }
                            result = dialog->choices[dialog->changed];
                        } else {
                            if (PRESSED(0x800) || (D_800BFB50.y > 64 && D_800BAFC0.y < 64)) {
                                i = cursor;
                                do {
                                    if (--i < 0) {
                                        i = 3;
                                    }
                                    if (ENABLED(i)) {
                                        cursor = i;
                                        break;
                                    }
                                } while (i != cursor);
                            }
                            if (PRESSED(0x400) || (D_800BFB50.y < -64 && D_800BAFC0.y > -64)) {
                                i = cursor;
                                do {
                                    if (++i >= 4) {
                                        i = 0;
                                    }
                                    if (ENABLED(i)) {
                                        cursor = i;
                                        break;
                                    }
                                } while (i != cursor);
                            }
                            if (PRESSED(0x4000)) {
                                result = dialog->choices[dialog->cancel];
                            }
                            if (PRESSED(0x8000)) {
                                result = dialog->choices[cursor];
                            }
                        }
                    }
                }

                if (D_80086EC4 <= 0) {
                    TextClip rect;

                    begin_scene_list(D_800BFDB0, 1);
                    bind_viewport(D_800BFDB0, 0, 0);
                    rect.x = rect.y = 0;
                    rect.width = 480;
                    rect.height = 240;
                    emit_rectangle_bounds(&rect, 0, 0, 0, 255);

                    y = 40;
                    for (i = 0; i < 6; i++) {
                        if (dialog->message[i]) {
                            column = (480 - (s32)text_line_width(&D_8008660C, dialog->message[i])) / 2;
                            draw_font_span(&D_8008660C, column, y, dialog->message[i],
                                           string_length(dialog->message[i]), 180, 180, 255, 255);
                        }
                        y += 15;
                    }

                    /* Align each response to the widest enabled caption. */
                    y += 15;
                    widthOrAlpha = 0;
                    for (i = 0; i < 4; i++) {
                        if (ENABLED(i)) {
                            CHOICE_LABEL(i);
                            width = text_line_width(&D_8008660C, caption);
                            if (width > widthOrAlpha) {
                                widthOrAlpha = width;
                            }
                        }
                    }
                    column = (440 - widthOrAlpha) / 2;
                    choiceIndex = 0;
                    for (i = 0; i < 4; i++) {
                        if (ENABLED(i)) {
                            ChoiceMarker marker = D_80093CD0;
                            red = 196;
                            green = 196;
                            blue = 196;
                            widthOrAlpha = 255;
                            marker.text[1] = 'A' + choiceIndex++;
                            if (cursor == i) {
                                red = green = blue;
                                blue = 0;
                                if (D_800C02D0 & 32) {
                                    widthOrAlpha = 80 + ((D_800C02D0 * 4) & 120);
                                } else {
                                    widthOrAlpha = 200 - ((D_800C02D0 * 4) & 120);
                                }
                            }
                            draw_font_span(&D_8008660C, column, y, marker.text, 3, red, green, blue, widthOrAlpha);
                            CHOICE_LABEL(i);
                            draw_font_span(&D_8008660C, column + 24, y, caption,
                                           string_length(caption), red, green, blue, widthOrAlpha);
                            y += 15;
                        }
                    }
                    if (dialog->buttons & 2) {
                        draw_font_span(&D_8008660C, 50, 220, D_80093CD4, 16, 90, 196, 90, 255);
                    }
                    if (dialog->buttons & 1) {
                        draw_font_span(&D_8008660C, 300, 220, D_80093CE8, 18, 90, 90, 196, 255);
                    }
                    submit_scene_list(&D_800C07C8);
                    D_80086EC4++;
                }
            }
            D_800C02D0++;
            break;
        case FRAME_DONE:
            D_80086EC4--;
            break;
        case PRE_NMI:
            music_stop_group(3, 0);
            D_80086EC4 += 3;
            break;
        }
    }
    set_video_blackout(1);
    scheduler_request_reset(&D_800C0E20);
    D_80086EC4 = 0;
    D_80086ECC = 2;
    return result;
}
