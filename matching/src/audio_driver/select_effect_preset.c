#include "sequence/mixer.h"
#include "sequence/commands.h"

s32 select_effect_preset(s32 index)
{
    if (index >= gDelayPresetCount) {
        return 1;
    } else {
        struct MixerAux *bus;

        load_delay_preset(gDelayPresets[index]);
        bus = gEffectMixer->aux;
        connect_effect_source(&bus->effect->base, 1, bus);
        return 0;
    }
}
