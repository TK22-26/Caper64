#include "sequence/track.h"

s32 start_sample_track(MusicTrack *track, SequenceTable *table, s32 sample,
                       s32 volume, s32 pan, s32 priority)
{
    reset_track_state(track);
    track->sample = sample;
    track->effects = table;
    track->volume = volume;
    track->balance = pan;
    track->handle = gNextAudioHandle++;
    track->priority = priority;
    if (table->data) {
        track->source = (SoundBank *)table->data;
    }
    track->pc = track->start = table->entries[sample].stream;
    return track->handle;
}
