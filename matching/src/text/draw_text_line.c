#include "screen_text.h"
#include "screen_clip.h"

void draw_text_line(ScreenFont *font, const char *text, u32 length, TextAlign align,
                    s32 left, s32 baseline, s32 width, s32 height,
                    u8 r, u8 g, u8 b, u8 a) {
    s32 x;

    SET_CLIP(left, baseline - font->ascent, left + width, baseline + height - font->ascent);
    x = left;
    switch (align) {
        case ALIGN_LEFT:
            break;
        case ALIGN_CENTER:
            x += (s32)(width - text_span_width(font, text, length)) / 2;
            break;
        case ALIGN_RIGHT:
            x = left + width - text_span_width(font, text, length);
            break;
    }
    draw_font_span(font, x, baseline, text, length, r, g, b, a);
    RESET_CLIP();
}
