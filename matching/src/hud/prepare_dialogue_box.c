#include "game_dialogue.h"
#include "game_strings.h"

extern char gNextPageKey[], gLastPageKey[], gDialogueFrameKey[];

void prepare_dialogue_box(void) {
    u32 remaining, offset, count;
    s32 *offsets, *lengths;
    f32 scale;

    remaining = string_length(gDialogueText);
    gDialogueLineCount = 0;
    gDialogueX = gDialogueFrameX;
    gDialogueY = gDialogueFrameY;
    offset = 0;
    if (remaining != 0) {
        s32 *lines = gDialogueLines;
        lengths = &lines[LINE_LENGTH];
        offsets = &lines[LINE_OFFSET];

        do {
            count = count_leading_spaces(gDialogueText + offset, remaining);
            offset += count;
            remaining -= count;
            count = measure_line_break(&gGameFont, gDialogueText + offset, remaining,
                                       gDialogueWidth - 2 * gDialoguePadding);
            *offsets = offset;
            *lengths = count;
            lengths += LINE_WORDS;
            offsets += LINE_WORDS;
            gDialogueLineCount++;
            offset += count;
            remaining -= count;
        } while (remaining != 0);
    }

    gNextPageMarker = resource_load_secondary(gResourceCatalog, gNextPageKey);
    gLastPageMarker = resource_load_secondary(gResourceCatalog, gLastPageKey);
    gDialogueFrame = resource_load_secondary(gResourceCatalog, gDialogueFrameKey);
    gDialogueFirstLine = 0;
    gLinesPerPage = (gDialogueHeight - 2 * gDialoguePadding) / (gGameFont.ascent + gGameFont.descent);
    gDialogueMaxHeight = gDialogueHeight;
    if (gLinesPerPage >= gDialogueLineCount) {
        gDialogueHeight = gDialogueLineCount * (gGameFont.ascent + gGameFont.descent) + 2 * gDialoguePadding;
    }

    gDialogueHeight += gNextPageMarker->height + (gNextPageMarker->height >> 1);
    scale = gDialogueWidth / 60.0f;
    gDialogueFrameX -= (s32)(2.0f * scale);
    scale = 1.0f / scale;
    gDialogueScaleX = (s32)(scale * 1024.0f);
    scale = gDialogueHeight / 55.0f;
    gDialogueFrameY -= (s32)(2.0f * scale);
    scale = 1.0f / scale;
    gDialogueScaleY = (s32)(scale * 1024.0f);
    if (gDemoActive) {
        gDemoPageTimer = gLinesPerPage * 20 + 30;
    }
}
