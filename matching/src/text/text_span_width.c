#include "screen_text.h"

u32 text_span_width(ScreenFont *font, const char *text, u32 length)
{
    u32 width = 0;

    for (; length; length--) {
        u8 character = *text;
        if (character >= font->first && font->last >= character) {
            character -= font->first;
            width += font->glyphs[character].width;
        }
        text++;
    }
    return width;
}
