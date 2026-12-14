#include "sound_source.h"
#include "sequence/playback.h"

void set_source_option(SoundSource *source, s32 option) {
    if (source->option != option) {
        source->option = option;
        adjust_voice_parameter(source->handle, option);
    }
}
