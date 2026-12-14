#include "display_list.h"
#include "screen_graphics.h"

extern void *gAmbientLight, *gDirectionalLights;
extern u32 gDirectionalLightCount;

void emit_scene_lighting(void *ambient, void *directional, s32 count) {
    u32 i;

    if (!count) {
        count++;
    }
    gDirectionalLightCount = count;
    gAmbientLight = ambient;
    gDirectionalLights = directional;
    /* The original sequence sets lighting on both sides of a pipeline sync. */
    SET_GEOMETRY(0x20000);
    PIPE_SYNC();
    SET_GEOMETRY(0x20000);
    EMIT(0xDB020000, count * 24);
    for (i = 0; i < (u32)count; i++) {
        LOAD_LIGHT((u8 *)directional + i * 16, i + 1);
    }
    LOAD_LIGHT(ambient, count + 1);
    PIPE_SYNC();
}
