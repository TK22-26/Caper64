#include "sequence/track.h"

s32 choose_track_slot(SongInfo *song, s32 index)
{
    MusicTrack *track;
    s32 i;
    s32 lowest, best;

    if (index < 0) {
        for (i = 0, track = gMusicTracks; i < 4; i++, track++) {
            if (!track->pc) {
                return i;
            }
        }
    }
    for (i = 4, track = gFirstVoiceTrack; i < gTrackCapacity; i++, track++) {
        if (!track->pc) {
            return i;
        }
    }

    i = 4;
    track = gFirstVoiceTrack;
    lowest = 0x7FFFFFFF;
    best = 3;
    for (; i < gTrackCapacity; i++, track++) {
        if (track->effects && track->priority <= lowest) {
            lowest = track->priority;
            best = i;
        }
    }
    if (best >= 4) {
        return best;
    }

    /* This particular retail scan checks the first slot each time. */
    for (i = 4, track = gFirstVoiceTrack; i < gTrackCapacity; i++) {
        if (!track->effects && track->song != song) {
            return i;
        }
    }
    for (i = 4, track = gFirstVoiceTrack; i < gTrackCapacity; i++, track++) {
        if (track->song == song && song->streams[index] == track->start) {
            return i;
        }
    }
    return index % (gTrackCapacity - 4) + 4;
}
