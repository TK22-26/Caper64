#include "screen_text.h"
#include "game_strings.h"

u32 measure_wrapped_height(ScreenFont *font, const char *text, s32 width) {
    u32 offset = 0;
    u32 height = 0;
    u32 remaining = string_length(text);
    u32 count;

    while (remaining != 0) {
        count = count_leading_spaces(text + offset, remaining);
        offset += count;
        remaining -= count;
        count = measure_line_break(font, text + offset, remaining, width);
        offset += count;
        remaining -= count;
        height += font->ascent + font->descent;
    }
    return height;
}
