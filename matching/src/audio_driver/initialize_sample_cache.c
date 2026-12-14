#include "sequence/worker.h"
#include "sequence/commands.h"

#include "sequence/bank.h"

void *initialize_sample_cache(s32 count, s32 bytes)
{
    s32 i;

    gSampleCartridgeHandle = pi_initialize_cartridge();
    gSampleDmaRequests = allocate_mixer_bytes(count * 2 * sizeof(DeviceMessage));
    gSampleDmaReplies = allocate_mixer_bytes(count * 2 * sizeof(void *));
    gSamplePagePool = allocate_mixer_bytes(count * sizeof(SamplePage));
    fill_mixer_bytes((u8 *)gSamplePagePool, 0, count * sizeof(SamplePage));

    for (i = 0; i < count - 1; i++) {
        gSamplePagePool[i].next = &gSamplePagePool[i] + 1;
        gSamplePagePool[i].next->previous = &gSamplePagePool[i];
        gSamplePagePool[i].data = allocate_mixer_bytes(bytes);
        gSamplePagePool[i].start = -1;
    }
    gSamplePagePool[i].data = allocate_mixer_bytes(bytes);
    gSamplePagePool[i].start = -1;
    gSamplePageBytes = bytes;
    gSampleDmaRequestCount = 0;
    gActiveSamplePages = NULL;
    gFreeSamplePages = gSamplePagePool;
    create_message_queue(&gSampleDmaReplyQueue, gSampleDmaReplies, count * 2);
    return (void *)audio_callback_address;
}
