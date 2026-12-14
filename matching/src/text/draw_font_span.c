#include "screen_text.h"
#include "screen_sprites.h"
#include "heap.h"

extern u8 gFontSetupList[];
extern ScreenSprite *gCachedFontAtlas;
extern DisplayCommand *gFontCommandEnd;
extern u8 gGlyphDrawn[512];

#define ATLAS ((ScreenSprite *)font->texture)
#define ATLAS_BYTES(texture) ((texture)->stride * (texture)->height)
#define ROW_WORDS (ATLAS->stride >> 3)
#define LOAD_ATLAS(bits) { \
    TILE_IMAGE(format, 2, 1, PHYSICAL(ATLAS->pixels)); \
    TILE_SETTINGS(format, 2, 0, 0x07080200); \
    LOAD_SYNC(); \
    { \
        DisplayCommand *block = gDisplayListCursor++; \
        s32 last; \
        block->first = 0xF3000000; \
        last = (ATLAS_BYTES(ATLAS) >> 1) - 1; \
        if (last > 2047) last = 2047; \
        block->second = 0x07000000 | ((last & 0xFFF) << 12) | \
                        (((ROW_WORDS + 2047) / ROW_WORDS) & 0xFFF); \
    } \
    PIPE_SYNC(); \
    TILE_SETTINGS(format, bits, ROW_WORDS, 0x00080200); \
    TILE_RECT(0xF2000000, 0, 0, 0, (ATLAS->width - 1) * 4, (ATLAS->height - 1) * 4); \
}

/* Texture commands use signed fixed-point coordinates. Clamp to the screen
 * and advance the sampling origin by the clipped portion of each glyph. */
#define GLYPH(ch) (font->glyphs[(ch)])
#define GLYPH_T(y, t) (((y) * 4) < 0 ? (t) - NONPOSITIVE(TEXEL_DELTA(y, 1024)) : (t))
#define DRAW_GLYPH(ch, left, top) { \
    EMIT(0xE4000000 | (CLIP_PIXEL((left) + GLYPH(ch).width) << 12) | \
         CLIP_PIXEL((top) + GLYPH(ch).ascent + GLYPH(ch).descent), \
         (CLIP_PIXEL(left) << 12) | CLIP_PIXEL(top)); \
    { \
        DisplayCommand *tex = gDisplayListCursor++; \
        s32 texS, texT; \
        tex->first = 0xE1000000; \
        texT = GLYPH(ch).t << 5; \
        texS = GLYPH(ch).s << 5; \
        tex->second = ((CLIP_S(left, texS, 1024) & 0xFFFF) << 16) | (GLYPH_T(top, texT) & 0xFFFF); \
    } \
    EMIT(0xF1000000, 0x04000400); \
}

/* An indexed texture shares the 4 KiB texture memory with its palette. */
static inline s32 atlas_fits(ScreenSprite *sprite) {
    u32 depth = sprite->format & 15;
    u32 format = sprite->format >> 4;

    if ((depth < 2) & (format == 0)) {
        return ATLAS_BYTES(sprite) <= 2048;
    }
    return ATLAS_BYTES(sprite) <= 4096;
}

void draw_font_span(ScreenFont *font, s32 x, s32 y, const char *text, u32 length,
                    u8 r, u8 g, u8 b, u8 a) {
    u32 i, j;
    u8 ch, current;
    s32 pen = x;
    s32 top, nextX;
    s32 loaded = 0;
    u32 depth = ATLAS->format & 15;
    u32 format = ATLAS->format >> 4;

    if (gCachedFontAtlas != ATLAS || gFontCommandEnd != gDisplayListCursor) {
        gCachedFontAtlas = ATLAS;
        EMIT(0xDE000000, (u32)gFontSetupList);
        if ((depth < 2) & (format == 0)) {
            if (ATLAS_BYTES(ATLAS) <= 2048) {
                if (depth == 0) {
                    LOAD_ATLAS(0);
                } else {
                    LOAD_ATLAS(depth & 3);
                }
                loaded = 1;
            }
        } else if (ATLAS_BYTES(ATLAS) <= 4096) {
            LOAD_ATLAS(depth & 3);
            loaded = 1;
        }
        if ((depth == 0) & (format == 0)) {
            LOAD_PALETTE(PHYSICAL(PALETTE_ADDRESS(ATLAS)), 16);
        } else if ((depth == 1) & (format == 0)) {
            LOAD_PALETTE(PHYSICAL(PALETTE_ADDRESS(ATLAS)), 256);
        }
        EMIT(0xD7000002, 0x80008000);
    } else {
        /* The statement macro form keeps GCC 2.7's atlas flag in s6
         * throughout the draw loop, leaving s7 for the text cursor. */
        do {
            if (atlas_fits(ATLAS)) {
                loaded = 1;
            }
        } while (0);
    }

    if (a == 255) {
        RENDER_MODE(0x0F0A7008);
    } else {
        RENDER_MODE(0x504240);
    }
    PRIMITIVE_COLOR(r, g, b, a);
    PIPE_SYNC();
    heap_fill(gGlyphDrawn, sizeof(gGlyphDrawn), 0);

    for (i = 0; i < length; i++) {
        current = text[i];
        if (current >= font->first && current <= font->last) {
            if (current != ' ') {
                ch = current - font->first;
                if (!gGlyphDrawn[i]) {
                    gGlyphDrawn[i] = 1;
                    top = y - GLYPH(ch).ascent;
                    if (!loaded) {
                        load_glyph_tile(font, ch);
                    }
                    DRAW_GLYPH(ch, pen, top);
                    pen += GLYPH(ch).width;
                    /* If only one tile fits, draw its later occurrences before reloading. */
                    nextX = pen;
                    for (j = i + 1; !loaded & (j < length); j++) {
                        current = text[j];
                        current -= font->first;
                        if (current == ch && !gGlyphDrawn[j]) {
                            gGlyphDrawn[j] = 1;
                            top = y - GLYPH(current).ascent;
                            DRAW_GLYPH(current, nextX, top);
                        }
                        nextX += GLYPH(current).width;
                    }
                } else {
                    pen += GLYPH(ch).width;
                }
            } else {
                ch = current - font->first;
                pen += GLYPH(ch).width;
            }
        }
    }
    PIPE_SYNC();
    gFontCommandEnd = gDisplayListCursor;
}
