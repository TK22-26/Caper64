#include "screen_sprites.h"

void draw_tinted_sprite(ScreenSprite *sprite, s32 x, s32 y, u32 dx, u32 dy,
                         s32 translucent, s32 mode, s32 filter, u8 r, u8 g, u8 b, u8 a) {
    u32 depth = sprite->format & 15;
    u32 format = sprite->format >> 4;

    SPRITE_SETUP(sprite, format, depth, filter);
    PRIMITIVE_COLOR(r, g, b, a);
    SPRITE_COMBINE((translucent != 0) | (a != 255), mode);

    DRAW_SPRITE_ROWS(sprite, format, depth, x, y, dx, dy);
    EMIT(0xDE000000, (u32)gSpriteSetupList);
}
