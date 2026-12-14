#include "sequence/track.h"

static __inline__ s32 begin_sample(MusicTrack *track, SequenceTable *table, s32 sample,
                                     s32 volume, s32 pan, s32 priority)
{
    reset_track_state(track);
    track->sample = sample;
    track->effects = table;
    track->volume = volume;
    track->balance = pan;
    track->priority = priority;
    track->handle = gNextAudioHandle++;
    if (table->data) {
        track->source = (SoundBank *)table->data;
    }
    track->pc = track->start = table->entries[sample].stream;
    return track->handle;
}

s32 request_effect_track(SequenceTable *table, s32 effect, s32 volume, s32 pan, s32 limit)
{
    s32 i;
    s32 lowest;
    MusicTrack *track;
    MusicTrack *candidate;

    if (limit == -1) {
        limit = table->entries[effect].flags;
    }
    /* The sentinel keeps the final test false until the loop selects a candidate. */
    lowest = limit + 1;
    for (i = 4, track = gFirstVoiceTrack; i < gTrackCapacity; i++, track++) {
        if (!track->pc) {
            return begin_sample(track, table, effect, volume, pan, limit);
        }
        if (track->effects && track->priority < lowest) {
            lowest = track->priority;
            candidate = track;
        }
    }
    if (lowest < limit) {
        return begin_sample(candidate, table, effect, volume, pan, limit);
    }
    return 0;
}
