#include "screen_text.h"
#include "game_strings.h"

void draw_wrapped_text(ScreenFont *font, const char *text, TextAlign align,
                       s32 left, s32 baseline, s32 width, TextClip *clip,
                       u8 r, u8 g, u8 b, u8 a) {
    draw_wrapped_span(font, text, string_length(text), align, left, baseline, width, clip,
                      r, g, b, a);
}
