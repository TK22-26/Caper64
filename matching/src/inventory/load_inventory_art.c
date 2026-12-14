#include "room_inventory.h"
#include "room_text.h"

extern u8 D_00A499B0[], D_00A50A80[], D_00A51E30[], D_00A52A50[];
extern u8 inventory_art_1_end_rom[], inventory_art_2_end_rom[];
extern void *D_800C02CC;
extern void *D_800BB4C0;
extern void *D_800B344C;

void *load_rom_block(u32 start, u32 length);

s32 load_inventory_art(void)
{
    D_800BB4C0 = load_rom_block((u32)D_00A50A80, (u32)inventory_art_2_end_rom - (u32)D_00A50A80);
    if (!D_800BB4C0) {
        return 0;
    }
    relocate_text_directory(D_800BB4C0);

    D_800B344C = load_rom_block((u32)D_00A51E30, (u32)D_00A52A50 - (u32)D_00A51E30);
    if (!D_800B344C) {
        return 0;
    }
    relocate_text_directory(D_800B344C);

    D_800C02CC = load_rom_block((u32)D_00A499B0, (u32)inventory_art_1_end_rom - (u32)D_00A499B0);
    if (!D_800C02CC) {
        return 0;
    }
    relocate_text_directory(D_800C02CC);
    return 1;
}
