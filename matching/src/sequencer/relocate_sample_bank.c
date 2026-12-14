#include "common.h"
#include "sequence/bank.h"

void write_back_all_data_cache(void);
void relocate_pointer_array(u32 *words, u32 base, s32 count);

static __inline__ f32 signed_tuning(u8 value)
{
    if (value & 0x80) {
        return (f32)(value - 256);
    }
    return (f32)value;
}

void relocate_sample_bank(SoundBank *base, void *samples)
{
    SoundBank *bank = base;
    s32 i;

    if (bank->state & 0x80000000) {
        return;
    }
    bank->state |= 0x80000000;
    relocate_pointer_array((u32 *)&bank->notes, (u32)bank, 3);
    relocate_pointer_array((u32 *)bank->waves, (u32)bank, bank->count);
    for (i = 0; i < bank->count; i++) {
        f32 *tuning = &bank->tuning[i];
        u8 value = *(u8 *)tuning;
        f32 pitch;
        WaveSample *wave;

        /* The first byte of each tuning slot holds cents before relocation. */
        pitch = signed_tuning(value);
        *tuning = pitch / 100.0;
        value = bank->notes[i] - 48;
        pitch = signed_tuning(value);
        *tuning += pitch;

        wave = bank->waves[i];
        if (!wave->relocated) {
            u32 address = wave->address;
            if ((address & 0xFF000000) != 0xFF000000) {
                address += (u32)samples;
                wave->address = address;
            }
            bank->waves[i]->relocated = 1;
            if (bank->waves[i]->loop) {
                bank->waves[i]->loop = (u8 *)bank->waves[i]->loop + (u32)base;
            }
            if (!bank->waves[i]->type) {
                bank->waves[i]->book = (u8 *)bank->waves[i]->book + (u32)base;
            }
        }
    }
    write_back_all_data_cache();
}
