#include "sequence/mixer.h"

s32 select_effect_preset(s32 index)
{
    if (index >= D_80090370) {
        return 1;
    } else {
        struct MixerAux *bus;

        load_delay_preset(D_80090374[index]);
        bus = D_800C0BA8->aux;
        connect_effect_source(&bus->effect->base, 1, bus);
        return 0;
    }
}
