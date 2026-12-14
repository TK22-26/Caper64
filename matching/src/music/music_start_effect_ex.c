#include "sequence/track.h"

s32 music_start_effect_ex(s32 effect, s32 volume, s32 pan, s32 restart, s32 priority)
{
    SequenceTable *table;
    MusicTrack *track;
    s32 i;
    s32 handle;

    if (!D_800B069C) {
        table = D_800B0698;
        if (!table) {
            D_800B0688 = NULL;
            return 0;
        }
    } else {
        table = D_800B069C;
        D_800B069C = NULL;
    }
    if (!D_800B0688) {
        D_800B0688 = (SoundBank *)table->data;
    }

    if (restart) {
        for (i = 4, track = D_800B0670; i < D_800B0664; i++, track++) {
            if (track->sample == effect && track->effects == table) {
                if (priority == -1) {
                    priority = table->entries[effect].flags;
                }
                handle = start_sample_track(track, table, effect, volume, pan, priority);
                D_800B0688 = NULL;
                return handle;
            }
        }
    }
    handle = request_effect_track(table, effect, volume, pan, priority);
    D_800B0688 = NULL;
    return handle;
}
