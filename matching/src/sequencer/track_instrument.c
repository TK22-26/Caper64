#include "sequence/track.h"

u8 *track_instrument(MusicTrack *track, u8 *cursor)
{
    s32 instrument = *cursor++;

    if (instrument & 0x80) {
        instrument = *cursor++ | ((instrument & 0x7F) << 8);
    }
    track->instrument = instrument;
    return cursor;
}
