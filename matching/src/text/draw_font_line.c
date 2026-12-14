#include "screen_text.h"
#include "game_strings.h"

void draw_font_line(ScreenFont *font, s32 x, s32 y, const char *text,
                    u8 r, u8 g, u8 b, u8 a)
{
    draw_font_span(font, x, y, text, string_length(text), r, g, b, a);
}
