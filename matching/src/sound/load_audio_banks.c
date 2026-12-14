#include "sequence/bank.h"
#include "heap.h"
#include "resources.h"
#include "startup.h"

extern u8 gDefaultBankRomEnd[], gEffectBankRomEnd[];
extern u8 gDefaultBankRomStart[], gDefaultSamplesRomStart[], gEffectSamplesRomStart[];
extern u8 gEffectBankRomStart[], gEffectTableRomStart[], gEffectTableRomEnd[];
extern SoundBank *gLoadedDefaultSoundBank, *gLoadedEffectBank;
extern SequenceTable *gLoadedEffectTable;

s32 load_audio_banks(void) {
    gLoadedDefaultSoundBank = load_rom_block(
        (u32)gDefaultBankRomStart, (u32)gDefaultBankRomEnd - (u32)gDefaultBankRomStart);
    if (gLoadedDefaultSoundBank != NULL) {
        init_sound_bank(gLoadedDefaultSoundBank, gDefaultSamplesRomStart);
        gLoadedEffectTable = load_rom_block(
            (u32)gEffectTableRomStart, (u32)gEffectTableRomEnd - (u32)gEffectTableRomStart);
        if (gLoadedEffectTable != NULL) {
            gLoadedEffectBank = load_rom_block(
                (u32)gEffectBankRomStart, (u32)gEffectBankRomEnd - (u32)gEffectBankRomStart);
            if (gLoadedEffectBank != NULL) {
                init_sound_bank(gLoadedEffectBank, gEffectSamplesRomStart);
                relocate_sequence_table(gLoadedEffectTable);
                set_table_data(gLoadedEffectTable, (u8 *)gLoadedEffectBank);
                return 1;
            }
            resource_deallocate(gLoadedEffectTable);
        }
        resource_deallocate(gLoadedDefaultSoundBank);
    }
    return 0;
}
