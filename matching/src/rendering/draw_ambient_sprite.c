#include "screen_sprites.h"

extern void *gAmbientLight;

void draw_ambient_sprite(ScreenSprite *sprite, s32 x, s32 y, u32 dx, u32 dy,
                         u8 a, s32 translucent, s32 mode, s32 filter) {
    u32 depth = sprite->format & 15;
    u32 format = sprite->format >> 4;

    SPRITE_SETUP(sprite, format, depth, filter);
    PRIMITIVE_COLOR(((u8 *)gAmbientLight)[0], ((u8 *)gAmbientLight)[1],
                    ((u8 *)gAmbientLight)[2], a);
    SPRITE_COMBINE(translucent, mode);

    DRAW_SPRITE_ROWS(sprite, format, depth, x, y, dx, dy);
    EMIT(0xDE000000, (u32)gSpriteSetupList);
}
