#ifndef CAPER_SCREEN_SPRITES_H
#define CAPER_SCREEN_SPRITES_H

#include "frame_buffers.h"
#include "screen_tiles.h"

/* Macro arguments are evaluated per packet. Pass expressions without side effects. */
#define PALETTE_ADDRESS(sprite) ((sprite)->pixels + (sprite)->height * (sprite)->stride)
#define LOAD_PALETTE(address, entries) { \
    EMIT(0xE3001001, 0x8000); \
    TILE_IMAGE(0, 2, 1, address); \
    EMIT(0xE8000000, 0); \
    EMIT(0xF5000100, 0x07000000); \
    LOAD_SYNC(); \
    EMIT(0xF0000000, 0x07000000 | (((entries) - 1) << 14)); \
    PIPE_SYNC(); \
}

/* Sprite strips transfer in 16-bit units. Sampling uses the native bit depth. */
#define BLOCK_END(bytes) (((u32)(bytes) >> 1) - 1)
#define LOAD_STRIP(sprite, format, bits, address, rows, wrap) { \
    TILE_IMAGE(format, 2, 1, PHYSICAL(address)); \
    TILE_SETTINGS(format, 2, 0, 0x07080000 | (wrap)); \
    LOAD_SYNC(); \
    { \
        DisplayCommand *block = gDisplayListCursor++; \
        u32 last; \
        block->first = 0xF3000000; \
        last = BLOCK_END((sprite)->stride * (rows)); \
        if (last > 2047) last = 2047; \
        block->second = 0x07000000 | ((last & 0xFFF) << 12); \
    } \
    PIPE_SYNC(); \
    TILE_SETTINGS(format, bits, (sprite)->stride >> 3, 0x00080000 | (wrap)); \
    TILE_RECT(0xF2000000, 0, 0, 0, ((sprite)->width - 1) * 4, ((rows) - 1) * 4); \
}

#define NONNEGATIVE(value) ((value) > 0 ? (value) : 0)
#define NONPOSITIVE(value) ((value) < 0 ? (value) : 0)
#define CLIP_PIXEL(value) (NONNEGATIVE((s16)((value) * 4)) & 0xFFF)
#define TEXEL_DELTA(pixel, step) (((s16)((pixel) * 4) * (s16)(step)) >> 7)
#define CLIP_S(left, s, dx) ((s16)((left) * 4) < 0 ? \
    ((s) - ((s16)(dx) < 0 ? NONNEGATIVE(TEXEL_DELTA(left, dx)) : NONPOSITIVE(TEXEL_DELTA(left, dx)))) : (s))
#define DRAW_STRIP(left, top, right, bottom, s, t, dx, dy) { \
    PIPE_SYNC(); \
    EMIT(0xD7000002, 0x80008000); \
    PIPE_SYNC(); \
    EMIT(0xE4000000 | (CLIP_PIXEL(right) << 12) | CLIP_PIXEL(bottom), \
         (CLIP_PIXEL(left) << 12) | CLIP_PIXEL(top)); \
    EMIT(0xE1000000, (((u32)CLIP_S(left, s, dx) & 0xFFFF) << 16) | ((t) & 0xFFFF)); \
    EMIT(0xF1000000, (((u32)(dx) & 0xFFFF) << 16) | ((dy) & 0xFFFF)); \
    PIPE_SYNC(); \
}

#define SPRITE_SETUP(sprite, format, depth, filter) { \
    PIPE_SYNC(); \
    CYCLE_TYPE(0); \
    if (filter) { \
        EMIT(0xE3001201, 0x2000); \
    } else { \
        EMIT(0xE3001201, 0); \
    } \
    EMIT(0xE3001001, 0); \
    EMIT(0xE3000F00, 0); \
    CLEAR_GEOMETRY(0x20401); \
    SET_GEOMETRY(0x200004); \
    EMIT(0xE3000C00, 0); \
    if (depth == 0) { \
        if (format == 0) { \
            LOAD_PALETTE(PHYSICAL(PALETTE_ADDRESS(sprite)), 16); \
        } \
    } else if (depth == 1) { \
        if (format == 0) { \
            LOAD_PALETTE(PHYSICAL(PALETTE_ADDRESS(sprite)), 256); \
        } \
    } \
}

#define SPRITE_COMBINE(blend, mode) { \
    if (blend) { \
        RENDER_MODE(0x504340); \
        if (mode) { \
            EMIT(0xFC119623, 0xFF2FFFFF); \
        } else { \
            EMIT(0xFC11FE23, 0xFFFFF7FB); \
        } \
    } else if (mode) { \
        EMIT(0xFC119623, 0xFF2FFFFF); \
        RENDER_MODE(0x0F0A7008); \
    } else { \
        EMIT(0xFC11FE23, 0xFFFFF7FB); \
        RENDER_MODE(0x0F0A4000); \
    } \
    PIPE_SYNC(); \
}

#define LOAD_ROWS(sprite, format, depth, offset, rows, wrap) { \
    if (depth == 0) { \
        LOAD_STRIP(sprite, format, 0, (sprite)->pixels + (offset), rows, wrap); \
    } else if (depth == 1) { \
        LOAD_STRIP(sprite, format, 1, (sprite)->pixels + (offset), rows, wrap); \
    } else { \
        LOAD_STRIP(sprite, format, 2, (sprite)->pixels + (offset), rows, wrap); \
    } \
}

/* Indexed images reserve half the texture memory for their palette.
 * Each transfer begins on an even row, including the final partial strip. */
#define DRAW_SPRITE_ROWS(sprite, format, depth, x, y, dx, dy) { \
    u32 capacity, rows, remaining; \
    u32 offset, drawn; \
    u32 stripBytes; \
    u32 width; \
    if ((depth < 2) & (format == 0)) { \
        capacity = 2048 / sprite->stride; \
    } else { \
        capacity = 4096 / sprite->stride; \
    } \
    capacity = (capacity >> 1) << 1; \
    stripBytes = capacity * sprite->stride; \
    width = (sprite->width << 10) / dx; \
    remaining = sprite->height; \
    drawn = 0; \
    offset = 0; \
    while (remaining) { \
        rows = remaining; \
        if (capacity < remaining) { \
            rows = capacity; \
        } \
        LOAD_ROWS(sprite, format, depth, offset, rows, 0x200); \
        DRAW_STRIP(x, drawn + y, x + width, \
                   drawn + y + ((rows << 10) / dy), 0, 0, dx, dy); \
        offset += stripBytes; \
        remaining -= rows; \
        drawn += rows; \
    } \
}

#endif
