#include "room_pak.h"
#include "screen_graphics.h"
#include "screen_text.h"
#include "scheduler.h"
#include "game_strings.h"
#include "sequence/playback.h"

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

extern PakDialog gPakDialogs[];
extern ScreenFont gPakFont;
extern const char gPakSkipSaveLoad[], gPakSkipSave[], gPakSkipLoad[], gPakReturnToOptions[];
extern const ChoiceMarker gPakChoiceMarker;
extern const char gPakExitHint[], gPakSelectHint[];
extern ScreenViewport gOverlayViewport[];

#define ENABLED(index) (dialog->choices[(index)] && !(dialog->disabled & (1u << (index))))
#define PRESSED(button) ((gPad.buttons & (button)) && !(gPrevPad.buttons & (button)))
#define CHOICE_LABEL(index) { \
    caption = dialog->choices[(index)]; \
    if (gStartupPakCheckComplete && \
        (caption == gPakSkipSaveLoad || caption == gPakSkipSave || caption == gPakSkipLoad)) { \
        caption = gPakReturnToOptions; \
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
        if (gPakDialogs[i].id == id) {
            dialog = &gPakDialogs[i];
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

    gMenuPendingFrames = 0;
    set_video_blackout(1);
    scheduler_request_reset(&gSceneScheduler);
    while (receive_message(&gFrameQueue, (void **)&message, 0) == -1) {}
    while (!result || gMenuPendingFrames > 0) {
        receive_message(&gFrameQueue, (void **)&message, 1);
        switch (*message) {
        case RETRACE:
            if (gRetraceCounter & 1) {
                if (controller_detect_accessory(0, 1)) {
                    gPrevPad = gPad;
                    controller_copy_input(&gPad);
                    if (!result) {
                        if (monitor) {
                            if ((gRetraceCounter & 3) == 3) {
                                status = poll_pak_status();
                            } else {
                                status = initial;
                            }
                        }
                        if (status != initial) {
                            if (gMenuPage == 1) {
                                refresh_pak_directory();
                            }
                            result = dialog->choices[dialog->changed];
                        } else {
                            if (PRESSED(0x800) || (gPad.y > 64 && gPrevPad.y < 64)) {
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
                            if (PRESSED(0x400) || (gPad.y < -64 && gPrevPad.y > -64)) {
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

                if (gMenuPendingFrames <= 0) {
                    TextClip rect;

                    begin_scene_list(gOverlayViewport, 1);
                    bind_viewport(gOverlayViewport, 0, 0);
                    rect.x = rect.y = 0;
                    rect.width = 480;
                    rect.height = 240;
                    emit_rectangle_bounds(&rect, 0, 0, 0, 255);

                    y = 40;
                    for (i = 0; i < 6; i++) {
                        if (dialog->message[i]) {
                            column = (480 - (s32)text_line_width(&gPakFont, dialog->message[i])) / 2;
                            draw_font_span(&gPakFont, column, y, dialog->message[i],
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
                            width = text_line_width(&gPakFont, caption);
                            if (width > widthOrAlpha) {
                                widthOrAlpha = width;
                            }
                        }
                    }
                    column = (440 - widthOrAlpha) / 2;
                    choiceIndex = 0;
                    for (i = 0; i < 4; i++) {
                        if (ENABLED(i)) {
                            ChoiceMarker marker = gPakChoiceMarker;
                            red = 196;
                            green = 196;
                            blue = 196;
                            widthOrAlpha = 255;
                            marker.text[1] = 'A' + choiceIndex++;
                            if (cursor == i) {
                                red = green = blue;
                                blue = 0;
                                if (gRetraceCounter & 32) {
                                    widthOrAlpha = 80 + ((gRetraceCounter * 4) & 120);
                                } else {
                                    widthOrAlpha = 200 - ((gRetraceCounter * 4) & 120);
                                }
                            }
                            draw_font_span(&gPakFont, column, y, marker.text, 3, red, green, blue, widthOrAlpha);
                            CHOICE_LABEL(i);
                            draw_font_span(&gPakFont, column + 24, y, caption,
                                           string_length(caption), red, green, blue, widthOrAlpha);
                            y += 15;
                        }
                    }
                    if (dialog->buttons & 2) {
                        draw_font_span(&gPakFont, 50, 220, gPakExitHint, 16, 90, 196, 90, 255);
                    }
                    if (dialog->buttons & 1) {
                        draw_font_span(&gPakFont, 300, 220, gPakSelectHint, 18, 90, 90, 196, 255);
                    }
                    submit_scene_list(&gFrameQueue);
                    gMenuPendingFrames++;
                }
            }
            gRetraceCounter++;
            break;
        case FRAME_DONE:
            gMenuPendingFrames--;
            break;
        case PRE_NMI:
            music_stop_group(3, 0);
            gMenuPendingFrames += 3;
            break;
        }
    }
    set_video_blackout(1);
    scheduler_request_reset(&gSceneScheduler);
    gMenuPendingFrames = 0;
    gMenuBlackFrames = 2;
    return result;
}
