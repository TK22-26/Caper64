#include "sequence/worker.h"

#include "sequence/bank.h"

SampleResolver audio_callback_address(void);

void *initialize_sample_cache(s32 count, s32 bytes)
{
    s32 i;

    D_800B06F8 = pi_initialize_cartridge();
    D_800B06CC = allocate_mixer_bytes(count * 2 * sizeof(DeviceMessage));
    D_800B06D0 = allocate_mixer_bytes(count * 2 * sizeof(void *));
    D_800B06C8 = allocate_mixer_bytes(count * sizeof(SamplePage));
    fill_mixer_bytes((u8 *)D_800B06C8, 0, count * sizeof(SamplePage));

    for (i = 0; i < count - 1; i++) {
        D_800B06C8[i].next = &D_800B06C8[i] + 1;
        D_800B06C8[i].next->previous = &D_800B06C8[i];
        D_800B06C8[i].data = allocate_mixer_bytes(bytes);
        D_800B06C8[i].start = -1;
    }
    D_800B06C8[i].data = allocate_mixer_bytes(bytes);
    D_800B06C8[i].start = -1;
    D_800B06D4 = bytes;
    D_800B06D8 = 0;
    D_800B06C0 = NULL;
    D_800B06C4 = D_800B06C8;
    create_message_queue(&D_800B06E0, D_800B06D0, count * 2);
    return (void *)audio_callback_address;
}
