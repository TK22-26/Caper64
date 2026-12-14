#include "sequence/worker.h"

/* The game installs these callbacks when it starts the audio runtime. */
AudioHooks gGameAudioHooks = {
    register_audio_queues,
    wait_audio_retraces,
    submit_audio_task,
};
