#include "sequence/bank.h"

SampleResolver audio_callback_address(void)
{
    return resolve_sample_address;
}
