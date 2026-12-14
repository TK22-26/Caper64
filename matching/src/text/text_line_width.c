#include "screen_text.h"

u32 text_line_width(ScreenFont *font, const char *text) {
    u32 width = 0;
    u8 ch;

    while ((ch = *text) != 0) {
        if (ch >= font->first && ch <= font->last) {
            ch -= font->first;
            width += font->glyphs[ch].width;
        }
        text++;
    }
    return width;
}
