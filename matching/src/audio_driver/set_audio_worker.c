#include "sequence/bank.h"
#include "sequence/worker.h"

void set_audio_worker(void *worker)
{
    gAudioWorkerScheduler = worker;
}
