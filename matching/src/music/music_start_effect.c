#include "sequence/track.h"

s32 music_start_effect(s32 effect)
{
    SequenceTable *table;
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
    handle = request_effect_track(table, effect, 128, 128, -1);
    D_800B0688 = NULL;
    return handle;
}
