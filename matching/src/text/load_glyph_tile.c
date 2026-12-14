#include "screen_text.h"
#include "screen_tiles.h"

#define ATLAS ((ScreenSprite *)font->texture)
#define GLYPH (font->glyphs[index])
/* The atlas tile includes its right edge. Each texture-memory word holds eight bytes. */
#define TEXEL_COUNT(left, right) ((right) - (left) + 1)
#define GLYPH_TEXELS TEXEL_COUNT(GLYPH.s, GLYPH.s + width)
#define TILE_WORDS(bytes) (((bytes) + 7) >> 3)
#define LOAD_GLYPH(bits, sourceBits, imageWidth, lineWords, step) { \
    TILE_IMAGE(ATLAS->format >> 4, sourceBits, imageWidth, PHYSICAL(ATLAS->pixels)); \
    TILE_SETTINGS(ATLAS->format >> 4, sourceBits, lineWords, 0x07080200); \
    LOAD_SYNC(); \
    TILE_RECT(0xF4000000, 7, GLYPH.s * (step), GLYPH.t * 4, \
              (GLYPH.s + width) * (step), (GLYPH.t + height) * 4); \
    PIPE_SYNC(); \
    TILE_SETTINGS(ATLAS->format >> 4, bits, lineWords, 0x00080200); \
    TILE_RECT(0xF2000000, 0, GLYPH.s * 4, GLYPH.t * 4, \
              (GLYPH.s + width) * 4, (GLYPH.t + height) * 4); \
}

void load_glyph_tile(ScreenFont *font, u8 index) {
    u16 width = GLYPH.width;
    u16 height = GLYPH.ascent + GLYPH.descent;
    u32 depth = ATLAS->format & 15;

    if (depth == 0) {
        /* Two 4-bit texels are read as one byte. */
        LOAD_GLYPH(0, 1, ATLAS->width >> 1, TILE_WORDS(GLYPH_TEXELS >> 1), 2);
    } else if (depth == 1) {
        LOAD_GLYPH(1, 1, ATLAS->width, TILE_WORDS(GLYPH_TEXELS), 4);
    } else {
        LOAD_GLYPH(2, 2, ATLAS->width, TILE_WORDS(GLYPH_TEXELS * 2), 4);
    }
    PIPE_SYNC();
}
