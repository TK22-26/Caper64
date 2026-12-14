#include "screen_sprites.h"

void draw_background_strips(ScreenSprite *sprite, s32 x, s32 y, s32 width, s32 height,
                            s32 startS, s32 startT, s32 dx, u32 dy) {
    u32 depth = sprite->format & 15;
    u32 format = sprite->format >> 4;
    u32 capacity, rows, drawn, t, advance;
    s32 offset, remaining;
    u32 wrap;
    s32 outputWidth;

    PIPE_SYNC();
    CYCLE_TYPE(0);
    EMIT(0xE3001201, 0);
    EMIT(0xE3001001, 0);
    EMIT(0xE3000F00, 0);
    CLEAR_GEOMETRY(0x220405);
    EMIT(0xE3000C00, 0);
    if (depth == 0) {
        if (format == 0) {
            LOAD_PALETTE(PALETTE_ADDRESS(sprite), 16);
        }
    } else if (depth == 1) {
        if (format == 0) {
            LOAD_PALETTE(PALETTE_ADDRESS(sprite), 256);
        }
    }
    RENDER_MODE(0x0F0A4000);
    EMIT(0xFCFFFFFF, 0xFFFCF279);
    PIPE_SYNC();

    outputWidth = width;
    wrap = sprite->wrap & 15;
    if ((depth < 2) & (format == 0)) {
        capacity = 2048 / sprite->stride;
    } else {
        capacity = 4096 / sprite->stride;
    }
    capacity = (capacity >> 1) << 1;

    /* Strips begin on even source rows. Keep the fractional start within that pair. */
    offset = ((startT / 1024) & ~1) * sprite->stride;
    drawn = 0;
    remaining = height * ((s32)dy / 1024.0f);
    t = startT & 0x7FF;
    while (remaining) {
        rows = remaining;
        if (capacity < (u32)remaining) {
            rows = capacity;
        }
        LOAD_ROWS(sprite, format, depth, offset, rows, wrap << 4);
        DRAW_STRIP(x, y + drawn, x + outputWidth, y + drawn + rows,
                   startS << 5, (t & 0x7FF) >> 5, dx, dy);

        offset += sprite->stride * rows;
        if (dy != 1024) {
            advance = (((((capacity << 10) - (t & 0x7FF)) << 10) / dy) + 1024) >> 10;
            t += dy * advance;
        } else {
            advance = capacity - (t >> 10);
            t = 0;
        }
        remaining -= rows;
        drawn += advance;
    }
    EMIT(0xDE000000, (u32)gSpriteSetupList);
}
