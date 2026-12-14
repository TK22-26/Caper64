#include "screen_text.h"

u32 measure_line_break(ScreenFont *font, const char *text, u32 length, u16 limit) {
    s32 done = 0;
    u32 index = 0;
    u32 lastSpace = 0;
    u32 width = 0;
    u32 count;
    u8 *cursor;

    /* The byte at length is a sentinel. A forced break consumes its CR,
     * but a wrap at whitespace leaves that space for the next line. */
    do {
        cursor = (u8 *)text + index;
        width += glyph_width(font, *cursor);
        if (*cursor == '\r' || width > limit) {
            done = 1;
            if (*cursor == '\r') {
                count = ++index;
            } else {
                count = lastSpace;
                if (*cursor == ' ') {
                    count = index;
                } else if (count == 0) {
                    count = index;
                }
            }
        } else {
            if (*cursor == ' ') {
                lastSpace = index;
            }
            count = index++;
        }
    } while (!done && index <= length);
    return count;
}
