#include "sequence/track.h"
#include "sequence/playback.h"

s32 music_start_effect_ex(s32 effect, s32 volume, s32 pan, s32 restart, s32 priority)
{
    SequenceTable *table;
    MusicTrack *track;
    s32 i;
    s32 handle;

    if (!gAlternateSequenceTable) {
        table = gSequenceTable;
        if (!table) {
            gPrimarySoundBank = NULL;
            return 0;
        }
    } else {
        table = gAlternateSequenceTable;
        gAlternateSequenceTable = NULL;
    }
    if (!gPrimarySoundBank) {
        gPrimarySoundBank = (SoundBank *)table->data;
    }

    if (restart) {
        for (i = 4, track = gFirstVoiceTrack; i < gTrackCapacity; i++, track++) {
            if (track->sample == effect && track->effects == table) {
                if (priority == -1) {
                    priority = table->entries[effect].flags;
                }
                handle = start_sample_track(track, table, effect, volume, pan, priority);
                gPrimarySoundBank = NULL;
                return handle;
            }
        }
    }
    handle = request_effect_track(table, effect, volume, pan, priority);
    gPrimarySoundBank = NULL;
    return handle;
}
