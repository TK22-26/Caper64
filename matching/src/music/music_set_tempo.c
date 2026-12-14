#include "sequence/track.h"

s32 music_set_tempo(s32 handle, s32 tempo)
{
    s32 i;
    MusicTrack *track;
    s32 count;

    if (!handle) {
        return 0;
    }
    if (tempo < 1) {
        tempo = 1;
    } else if (tempo > 256) {
        tempo = 256;
    }
    i = 0;
    track = D_800B066C;
    count = 0;
    for (; i < D_800B0664; i++, track++) {
        if (track->handle == handle) {
            track->tempoScale = tempo;
            track->tempo = (track->baseTempo * tempo) >> 7;
            count++;
        }
    }
    return count;
}
