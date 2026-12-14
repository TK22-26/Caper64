#include "sequence/track.h"

s32 music_start_effect(s32 effect)
{
    SequenceTable *table;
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
    handle = request_effect_track(table, effect, 128, 128, -1);
    gPrimarySoundBank = NULL;
    return handle;
}
