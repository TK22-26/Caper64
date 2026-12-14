#include "sequence/track.h"

u8 *set_music_tempo(MusicTrack *track, u8 *pc)
{
    s32 base = (*pc++ * 96 * 256) / 120 / gMusicTicksPerSecond;
    s32 tempo = (base * track->tempoScale) >> 7;
    MusicTrack *other;
    s32 i;

    if (track->effects) {
        track->tempo = base;
    } else {
        for (i = 0, other = gMusicTracks; i < gTrackCapacity; i++, other++) {
            if (other->song == track->song) {
                other->baseTempo = base;
                other->tempo = tempo;
            }
        }
    }
    return pc;
}
