#include "sequence/worker.h"

void audio_worker_loop(void *argument)
{
    AudioJob job;
    s32 count;
    u32 index = 0;
    u32 busy, queued;
    AudioFrame *frame;
    AudioCommand *end;

    job.code = D_800839F0;
    job.codeData = D_80092A30;
    job.commands = D_800B08C8;
    ((AudioHooks *)D_8009039C)->setup(D_8009039C);

    for (;;) {
        ((AudioHooks *)D_8009039C)->wait();
        busy = ai_status();
        queued = ai_buffer_length() >> 2;
        if (busy & 0x80000000) {
            continue;
        }

        age_sample_cache();
        /* Retail reads the previous command count on the first pass too.
         * The pending buffer starts null, so it cannot be queued then. */
        if ((D_800903A0 != NULL) & (count != 0)) {
            queue_ai_buffer((u8 *)D_800903A0->samples, D_800903A0->count * 4);
        }

        frame = &D_800B08C4[index];
        frame->count = choose_audio_frame(queued);
        end = build_mixer_frame(D_800B08C8, &count, guest_physical_address(frame->samples), frame->count);
        if (count) {
            job.bytes = (end - D_800B08C8) * sizeof(AudioCommand);
            ((AudioHooks *)D_8009039C)->submit(&job);
            D_800903A0 = frame;
        }
        index = (index + 1) % AUDIO_BUFFERS;
    }
}
