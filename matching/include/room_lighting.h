#ifndef CAPER_ROOM_LIGHTING_H
#define CAPER_ROOM_LIGHTING_H

#include "room_actors.h"

typedef struct {
    u8 rgb[4], copy[4];
} RoomLightColor;

typedef struct {
    RoomLightColor color;
    u8 direction[4];
    u32 reserved;
} RoomLight;

typedef struct {
    RoomLightColor ambient;
    RoomLight lights[3];
} RoomLighting;

extern RoomLighting D_800849D0;
extern s32 D_800B3298, D_800C06C4;
extern u8 D_800B328C, D_800C02C0, D_800B329C;
extern u8 D_800C15D0, D_800BAFEC, D_800BB0B1;
extern u32 D_800BB000, D_800B2FD0;

void scale_camera_rgb(u32 scale, u8 *source, u8 *destination);
void tint_cutscene_color(u32 scale, u8 *source, u8 *destination);

/* The RSP light format stores each RGB triplet twice. */
#define SET_LIGHT_COLOR(light, source) { \
    (light).rgb[0] = (source)[0]; \
    (light).rgb[1] = (source)[1]; \
    (light).rgb[2] = (source)[2]; \
    (light).rgb[3] = 0; \
    (light).copy[0] = (source)[0]; \
    (light).copy[1] = (source)[1]; \
    (light).copy[2] = (source)[2]; \
    (light).copy[3] = 0; \
}

#define SET_LIGHT_DIRECTION(light, source) { \
    (light).direction[0] = (source)[0]; \
    (light).direction[1] = (source)[1]; \
    (light).direction[2] = (source)[2]; \
    (light).direction[3] = 0; \
}

#endif
