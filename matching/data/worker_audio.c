#include "sequence/worker.h"

/* The worker starts with its own scheduler hooks. set_audio_config
 * switches the pointer to the game's hooks without changing this table. */
AudioHooks gDefaultAudioHooks = {
    subscribe_audio_worker,
    wait_for_audio_frame,
    run_audio_task,
};

AudioHooks *gAudioWorkerHooks = &gDefaultAudioHooks;
