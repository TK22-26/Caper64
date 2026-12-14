#include "game_dialogue.h"
#include "display_list.h"
#include "scene_view.h"
#include "game_strings.h"

extern ScreenFont gCreditsFont;
extern ScreenViewport gPreviewViewport[], gOverlayViewport[];
extern ScreenSprite *gCourageHudSprite, *gCourageSprites[], *gDialogueSprite;
extern Basis gPreviewView;
extern u8 gItemLighting[];
extern char gDemoMessage[], gCatchIntroMessage[], gCatchTimerFormat[];
extern u32 gCourageBarWidth;
extern s32 gCourageDisplayState, gCutsceneActive, gCutsceneTrackReady, gRetraceCounter;
extern s32 gDialogueSpriteY, gCatchIntroTimer, gCatchTimer, gDialogueSpriteX;
extern TextAlign gDialogueAlign;
extern void *gHudMessageTable;
extern const char *gHudMessageKey;
extern u8 gHudSpriteRed, gHudSpriteGreen, gHudSpriteBlue, gHudSpriteAlpha;
extern u8 gDialogueFrameRed, gDialogueFrameGreen, gDialogueFrameBlue, gDialogueFrameAlpha;
extern u8 gDialogueRed, gDialogueGreen, gDialogueBlue, gDialogueAlpha;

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
        value += step * ((16 - gPlayerCourage * 2) >> 1); \
    } \
}

#define LINE_HEIGHT (gGameFont.ascent + gGameFont.descent)
#define LINE_WORD(i, field) gDialogueLines[((i) + gDialogueFirstLine) * LINE_WORDS + (field)]

#define DRAW_PAGE_MARKER(sprite, mode) do { \
    draw_tinted_sprite(sprite, gDialogueX + (gDialogueWidth - (sprite)->width) / 2, \
                       gDialogueY + gDialogueHeight - ((sprite)->height + ((sprite)->height >> 3)), \
                       1024, 1024, 0, mode, 0, gDialogueRed, gDialogueGreen, gDialogueBlue, gDialogueAlpha); \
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
    if (gDemoActive) {
        s32 opacity;
        if (gRetraceCounter & 16) {
            opacity = (gRetraceCounter & 15) * 8 + 80;
        } else {
            opacity = 200 - (gRetraceCounter & 15) * 8;
        }
        draw_font_line(&gCreditsFont, (s32)(480 - text_line_width(&gCreditsFont, gDemoMessage)) / 2,
                       128, gDemoMessage, 240, 240, 240, opacity);
    }

    /* Fade the screen before drawing the HUD objects and their text. */
    if (gFadeFramesLeft) {
        gFadeFramesLeft--;
        gFadeAlphaQ16 += gFadeStepQ16;
        gFadeAlpha = gFadeAlphaQ16 / 65536;
    }
    if (gFadeAlpha) {
        emit_colored_rectangle(0, 0, 480, 240, gFadeRed, gFadeGreen, gFadeBlue, gFadeAlpha);
    }

    EMIT(0xDB080000, 0x3200CF00);
    bind_viewport(gPreviewViewport, frame, 0);
    emit_scene_lighting(gItemLighting, gItemLighting + 8, 2);
    EMIT(0xFB000000, 0xE0E0E0FF);
    resource_identity_matrix(&gPreviewView);
    set_scene_view(&gPreviewView);
    object_reset_depth_buckets();
    object_sort_list_b();
    draw_sorted_objects();
    EMIT(0xFB000000, ((u32)gEnvironmentRed << 24) | (gEnvironmentGreen << 16) | (gEnvironmentBlue << 8) | 255);
    bind_viewport(gOverlayViewport, frame, 0);

    /* The courage gauge drops out while a dialogue box is visible. */
    switch ((u32)gCourageDisplayState) {
        case COURAGE_VISIBLE:
            if (gCutsceneActive) {
                if (!gCutsceneTrackReady) {
                    gCourageDisplayState = COURAGE_FADING;
                } else {
                    gCourageDisplayState = COURAGE_HIDDEN;
                }
            } else if (gHudMode == 3) {
                gCourageDisplayState = COURAGE_HIDDEN;
            }
            break;
        case COURAGE_FADING:
            if (gCutsceneActive) {
                if (gCutsceneTrackReady) {
                    gCourageDisplayState = COURAGE_HIDDEN;
                }
            } else if (!gFadeAlpha && !gFadeFramesLeft) {
                gCourageDisplayState = COURAGE_VISIBLE;
            }
            break;
        case COURAGE_HIDDEN:
            if (!gCutsceneActive && gHudMode != 3) {
                gCourageDisplayState = COURAGE_FADING;
            }
            break;
    }

    if (gCourageBarWidth < gPlayerCourage * 8u) {
        gCourageBarWidth++;
    } else if (gCourageBarWidth > gPlayerCourage * 8u) {
        gCourageBarWidth--;
    }
    PULSE(gCourageRed, gCourageRedStep, gCourageRedMin, gCourageRedMax);
    PULSE(gCourageGreen, gCourageGreenStep, gCourageGreenMin, gCourageGreenMax);
    PULSE(gCourageBlue, gCourageBlueStep, gCourageBlueMin, gCourageBlueMax);
    PULSE(gCourageAlpha, gCourageAlphaStep, gCourageAlphaMin, gCourageAlphaMax);

    gauge.x = 38;
    gauge.y = 83;
    gauge.width = gCourageBarWidth + 1;
    gauge.height = 4;
    switch ((u32)gCourageDisplayState) {
        case COURAGE_VISIBLE:
            draw_tinted_sprite(gCourageSprites[gPlayerCourage], 34, 16, 1024, 1024, 0, 1, 0, 255, 255, 255, 255);
            emit_rectangle_bounds(&gauge, gCourageRed, gCourageGreen, gCourageBlue, gCourageAlpha);
            draw_tinted_sprite(gCourageHudSprite, 34, 80, 1024, 1024, 0, 1, 0,
                               gHudSpriteRed, gHudSpriteGreen, gHudSpriteBlue, gHudSpriteAlpha);
            break;
        case COURAGE_FADING:
            draw_tinted_sprite(gCourageSprites[gPlayerCourage], 34, 16, 1024, 1024, 1, 1, 0,
                               255, 255, 255, 255 - gFadeAlpha);
            emit_rectangle_bounds(&gauge, gCourageRed, gCourageGreen, gCourageBlue, 255 - gFadeAlpha);
            draw_tinted_sprite(gCourageHudSprite, 34, 80, 1024, 1024, 1, 1, 0,
                               gHudSpriteRed, gHudSpriteGreen, gHudSpriteBlue, 255 - gFadeAlpha);
            break;
        case COURAGE_HIDDEN:
            break;
    }

    switch ((u32)gHudMode) {
        case 0:
            break;
        case 1:
            if (gCatchIntroTimer) {
                draw_font_line(&gGameFont, (480 - text_line_width(&gGameFont, gCatchIntroMessage)) / 2,
                               110, gCatchIntroMessage, 196, 196, 196, 255);
            }
            format_to_string(timer, gCatchTimerFormat, gCatchTimer / 30);
            draw_font_line(&gGameFont, (480 - text_line_width(&gGameFont, timer)) / 2,
                           35, timer, 196, 196, 196, 255);
            break;
        case 2:
            message.x = 70;
            message.y = 145;
            message.width = 340;
            text = resolve_text_key(gHudMessageTable, gHudMessageKey);
            if (text) {
                message.height = measure_wrapped_height(&gGameFont, text, message.width);
                panel.x = message.x - 4;
                panel.y = message.y - 4;
                panel.width = message.width + 8;
                panel.height = message.height + 8;
                emit_rectangle_bounds(&panel, 0, 0, 112, 160);
                draw_wrapped_text(&gGameFont, text, ALIGN_CENTER, message.x,
                                  message.y + gGameFont.ascent, message.width, &message,
                                  196, 196, 196, 255);
            }
            break;
        case 3:
            /* The last page shrinks to the number of lines still visible. */
            lines = gDialogueLineCount - gDialogueFirstLine;
            if (lines > gLinesPerPage) {
                lines = gLinesPerPage;
            }
            if (gDialogueFirstLine + lines >= gDialogueLineCount) {
                gDialogueHeight = lines * LINE_HEIGHT + 2 * gDialoguePadding;
                gDialogueHeight += gNextPageMarker->height + (gNextPageMarker->height >> 2);
            } else {
                gDialogueHeight = gDialogueMaxHeight;
                if (gLinesPerPage >= gDialogueLineCount) {
                    gDialogueHeight = gDialogueLineCount * LINE_HEIGHT + 2 * gDialoguePadding;
                }
                gDialogueHeight += gNextPageMarker->height + (gNextPageMarker->height >> 2);
            }
            scale = gDialogueHeight / 55.0f;
            gDialogueFrameY = gDialogueY - (s32)(2.0f * scale);
            scale = 1.0f / scale;
            gDialogueScaleY = (s32)(scale * 1024.0f);
            mode = 1;
            draw_tinted_sprite(gDialogueFrame, gDialogueFrameX, gDialogueFrameY, gDialogueScaleX, gDialogueScaleY,
                               1, mode, 1, gDialogueFrameRed, gDialogueFrameGreen,
                               gDialogueFrameBlue, gDialogueFrameAlpha);
            if (gDialogueSprite != NULL) {
                draw_tinted_sprite(gDialogueSprite, gDialogueSpriteX, gDialogueSpriteY, 1024, 1024,
                                   0, mode, 0, 255, 255, 255, 255);
            }
            lines = gDialogueLineCount - gDialogueFirstLine;
            if (lines > gLinesPerPage) {
                lines = gLinesPerPage;
            }
            if (gDialogueFirstLine + lines >= gDialogueLineCount) {
                DRAW_PAGE_MARKER(gLastPageMarker, mode);
            } else {
                DRAW_PAGE_MARKER(gNextPageMarker, mode);
            }

            y = gDialogueY + gDialoguePadding + gGameFont.ascent;
            for (i = 0; i < lines; i++) {
                draw_text_line(&gGameFont, gDialogueText + LINE_WORD(i, LINE_OFFSET),
                               LINE_WORD(i, LINE_LENGTH), gDialogueAlign, gDialogueX + gDialoguePadding, y,
                               gDialogueWidth - 2 * gDialoguePadding, gDialogueHeight - 2 * gDialoguePadding,
                               gDialogueRed, gDialogueGreen, gDialogueBlue, gDialogueAlpha);
                y += LINE_HEIGHT;
            }
            break;
        case 4:
            break;
    }
}
