#include "audio_transition.h"
#include "sound_source.h"
#include "scheduler.h"
#include "sequence/worker.h"
#include "heap.h"
#include "sequence/commands.h"
#include "startup.h"

s32 initialize_audio_runtime(void) {
    WorkerConfig config;
    s32 initialized = 0;
    s32 i;
    void *heap;

    gListenerPosition.x = gListenerPosition.y = gListenerPosition.z = 0;
    for (i = 0; i < 8; i++) {
        gAudioTransitions[i].data = NULL;
        gAudioTransitions[i].destination = NULL;
        gAudioTransitions[i].handle = 0;
        gAudioTransitions[i].kind = AUDIO_FREE;
    }
    gAudioTransitionWriteIndex = 0;

    heap = resource_allocate(0x3D000);
    if (heap != NULL) {
        gSoundSourceList = NULL;
        config.flags = 0;
        config.voices = 30;
        config.worker = &gSceneScheduler;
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
        set_audio_config(&gGameAudioHooks);
        initialized = music_initialize(&config);
        if (initialized) {
            queue_effect_change(2);
        }
    }
    return initialized;
}
