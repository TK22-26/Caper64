#include "sound_source.h"

extern s32 adjust_voice_parameter(s32 handle, s32 value);

void set_source_option(SoundSource *source, s32 option) {
    if (source->option != option) {
        source->option = option;
        adjust_voice_parameter(source->handle, option);
    }
}
