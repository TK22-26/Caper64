#include "screen_text.h"

u32 glyph_width(ScreenFont *font, u8 character)
{
    if (character < font->first || character > font->last) {
        return 0;
    }
    character -= font->first;
    return font->glyphs[character].width;
}
