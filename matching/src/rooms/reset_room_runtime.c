#include "room_runtime.h"
#include "screen_graphics.h"

extern s32 D_800B3298, D_800C06C4, D_800C02D0;
extern s32 D_800BAFF0, D_800C15C8, D_800BB170;
extern void *D_800BBA70[18], *D_800B3288;
extern u64 read_system_time(void);
extern void set_random_seed(u32 seed);
extern void load_triangle_mesh(void *mesh);
extern void initialize_perspective(s32 fieldOfView, s32 aspect, s32 nearClip, s32 farClip,
                                   s32 width, s32 height, s32 left, s32 top, void *viewport);
extern void *create_item_preview(void);

s32 reset_room_runtime(void) {
    s32 i;

    set_random_seed((u32)read_system_time());
    load_triangle_mesh(D_800B2F70);
    D_800B3298 = 4096;
    D_800C06C4 = 4096;
    D_800C02D0 = 0;
    D_800B2E40 = NULL;
    D_800C023C[0] = NULL;
    D_800BBB18[0] = NULL;
    D_800C026C[0] = NULL;
    D_800BB038[0] = NULL;
    D_800B2FF0 = NULL;
    D_800BAFE4 = NULL;
    D_800BAFF0 = 0;
    D_800C15C8 = 0;
    D_800BB170 = 0;
    D_800B7960 = D_800B2F70;
    initialize_perspective(0x2AA, 0x1555, 50, 4096, 480, 240, 0, 0, D_800BB7F0);
    for (i = 17; i >= 0; i--) {
        D_800BBA70[i] = NULL;
    }
    D_800BFB88 = 0;
    D_800B3288 = create_item_preview();
    if (D_800B3288 != NULL) {
        bind_font_textures();
        return 1;
    }
    return 0;
}
