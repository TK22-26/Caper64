#include "screen_text.h"
#include "screen_clip.h"

void draw_wrapped_span(ScreenFont *font, const char *text, u32 length, TextAlign align,
                       s32 left, s32 baseline, s32 width, TextClip *clip,
                       u8 r, u8 g, u8 b, u8 a) {
    u32 offset = 0;
    u32 count;
    s32 x = left;

    SET_CLIP(clip->x, clip->y, clip->x + clip->width, clip->y + clip->height);
    while (length != 0) {
        count = count_leading_spaces(text + offset, length);
        offset += count;
        length -= count;
        count = measure_line_break(font, text + offset, length, width);

        if (baseline - (s32)font->ascent < clip->y + clip->height &&
            baseline + (s32)font->descent >= clip->y) {
            switch (align) {
                case ALIGN_LEFT:
                    x = left;
                    break;
                case ALIGN_CENTER:
                    x = left + (width - text_span_width(font, text + offset, count)) / 2;
                    break;
                case ALIGN_RIGHT:
                    x = left + width - text_span_width(font, text + offset, count);
                    break;
            }
            draw_font_span(font, x, baseline, text + offset, count, r, g, b, a);
        }
        offset += count;
        length -= count;
        baseline += font->ascent + font->descent;
    }
    RESET_CLIP();
}
