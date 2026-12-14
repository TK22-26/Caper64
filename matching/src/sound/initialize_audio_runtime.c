#include "audio_transition.h"
#include "sound_source.h"
#include "scheduler.h"
#include "sequence/worker.h"

void queue_effect_change(s32 effect);

s32 initialize_audio_runtime(void) {
    WorkerConfig config;
    s32 initialized = 0;
    s32 i;
    void *heap;

    D_800946F4.x = D_800946F4.y = D_800946F4.z = 0;
    for (i = 0; i < 8; i++) {
        D_80094740[i].data = NULL;
        D_80094740[i].destination = NULL;
        D_80094740[i].handle = 0;
        D_80094740[i].kind = AUDIO_FREE;
    }
    D_800947E0 = 0;

    heap = resource_allocate(0x3D000);
    if (heap != NULL) {
        D_800946F0 = NULL;
        config.flags = 0;
        config.voices = 30;
        config.worker = &D_800C0E20;
        config.priority = 90;
        config.heap = heap;
        config.heapSize = 0x3D000;
        config.bank = NULL;
        config.samples = NULL;
        config.effects = NULL;
        config.commandCount = 128;
        config.sampleRate = 22050;
        config.updates = 256;
        config.maxCommands = 0x1800;
        config.frames = 2;
        config.pageCount = 60;
        config.pageSize = 0x600;
        config.cartridge = NULL;
        set_audio_config(&D_80084980);
        initialized = music_initialize(&config);
        if (initialized) {
            queue_effect_change(2);
        }
    }
    return initialized;
}
