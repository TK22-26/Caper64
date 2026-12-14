#include "room_inventory.h"
#include "room_text.h"

extern u8 gSharedTextRomStart[], gInspectionTextRomStart[], gItemTextRomStart[], gItemTextRomEnd[];
extern u8 gSharedTextRomEnd[], gInspectionTextRomEnd[];
extern void *gSharedTextDirectory;
extern void *gInspectionTextDirectory;
extern void *gItemTextDirectory;

s32 load_inventory_art(void)
{
    gInspectionTextDirectory = load_rom_block(
        (u32)gInspectionTextRomStart, (u32)gInspectionTextRomEnd - (u32)gInspectionTextRomStart);
    if (!gInspectionTextDirectory) {
        return 0;
    }
    relocate_text_directory(gInspectionTextDirectory);

    gItemTextDirectory = load_rom_block(
        (u32)gItemTextRomStart, (u32)gItemTextRomEnd - (u32)gItemTextRomStart);
    if (!gItemTextDirectory) {
        return 0;
    }
    relocate_text_directory(gItemTextDirectory);

    gSharedTextDirectory = load_rom_block(
        (u32)gSharedTextRomStart, (u32)gSharedTextRomEnd - (u32)gSharedTextRomStart);
    if (!gSharedTextDirectory) {
        return 0;
    }
    relocate_text_directory(gSharedTextDirectory);
    return 1;
}
