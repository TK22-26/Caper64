#include "common.h"
#include "sdk/effects.h"

s32 set_delay_parameter(DelayEffect *effect, s32 parameter, s32 *value)
{
    s32 field = (parameter - 2) % 8;
    s32 index = (parameter - 2) / 8;
    s32 setting = *value;

    switch (field) {
    case 0:
        effect->taps[index].input = setting & ~7;
        break;
    case 1:
        effect->taps[index].output = setting & ~7;
        break;
    case 3:
        effect->taps[index].feedback = setting;
        break;
    case 2:
        effect->taps[index].feedforward = setting;
        break;
    case 4:
        effect->taps[index].gain = setting;
        break;
    case 5:
        effect->taps[index].increment = 2.0 * (setting / 1000.0f) / gAudioMixer->sampleRate;
        break;
    case 6:
        effect->taps[index].depth = ((f32)setting / 173123.404906676)
            * (effect->taps[index].output - effect->taps[index].input);
        break;
    case 7:
        if (effect->taps[index].lowPass != NULL) {
            effect->taps[index].lowPass->cutoff = setting;
            build_low_pass_coefficients(effect->taps[index].lowPass);
        }
        break;
    }
    return 0;
}
