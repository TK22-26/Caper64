#include "sequence/worker.h"

void audio_worker_loop(void *argument)
{
    AudioJob job;
    s32 count;
    u32 index = 0;
    u32 busy, queued;
    AudioFrame *frame;
    AudioCommand *end;

    job.code = gAudioMicrocode;
    job.codeData = gAudioMicrocodeData;
    job.commands = gAudioCommandBuffer;
    ((AudioHooks *)gAudioWorkerHooks)->setup(gAudioWorkerHooks);

    for (;;) {
        ((AudioHooks *)gAudioWorkerHooks)->wait();
        busy = ai_status();
        queued = ai_buffer_length() >> 2;
        if (busy & 0x80000000) {
            continue;
        }

        age_sample_cache();
        /* Retail reads the previous command count on the first pass too.
         * The pending buffer starts null, so it cannot be queued then. */
        if ((gPendingAudioFrame != NULL) & (count != 0)) {
            queue_ai_buffer((u8 *)gPendingAudioFrame->samples, gPendingAudioFrame->count * 4);
        }

        frame = &gAudioFrames[index];
        frame->count = choose_audio_frame(queued);
        end = build_mixer_frame(gAudioCommandBuffer, &count, guest_physical_address(frame->samples), frame->count);
        if (count) {
            job.bytes = (end - gAudioCommandBuffer) * sizeof(AudioCommand);
            ((AudioHooks *)gAudioWorkerHooks)->submit(&job);
            gPendingAudioFrame = frame;
        }
        index = (index + 1) % AUDIO_BUFFERS;
    }
}
