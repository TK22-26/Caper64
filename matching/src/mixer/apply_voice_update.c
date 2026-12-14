#include "common.h"
#include "sdk/mixer.h"

s32 apply_voice_update(PhysicalVoice *voice, s32 parameter, void *value)
{
    configure_voice_decoder(voice, parameter, value);
    return 0;
}
