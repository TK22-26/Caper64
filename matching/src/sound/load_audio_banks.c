#include "sequence/bank.h"

extern u8 sound_pointers_end[], song_bank_end[];
extern u8 D_0005CEF0[], D_00061A30[], D_002275E0[];
extern u8 D_0054B8D0[], D_005561A0[], D_005581A0[];
extern SoundBank *D_800BB874, *D_800BBAD8;
extern SequenceTable *D_800B3278;
extern void *load_rom_block(u32 start, u32 size);
extern void resource_deallocate(void *data);

s32 load_audio_banks(void) {
    D_800BB874 = load_rom_block((u32)D_0005CEF0, (u32)sound_pointers_end - (u32)D_0005CEF0);
    if (D_800BB874 != NULL) {
        init_sound_bank(D_800BB874, D_00061A30);
        D_800B3278 = load_rom_block((u32)D_005561A0, (u32)D_005581A0 - (u32)D_005561A0);
        if (D_800B3278 != NULL) {
            D_800BBAD8 = load_rom_block((u32)D_0054B8D0, (u32)song_bank_end - (u32)D_0054B8D0);
            if (D_800BBAD8 != NULL) {
                init_sound_bank(D_800BBAD8, D_002275E0);
                relocate_sequence_table(D_800B3278);
                set_table_data(D_800B3278, (u8 *)D_800BBAD8);
                return 1;
            }
            resource_deallocate(D_800B3278);
        }
        resource_deallocate(D_800BB874);
    }
    return 0;
}
