#include "sequence/track.h"

u8 *track_length(MusicTrack *track, u8 *cursor)
{
    s32 length = *cursor++;

    if (length >= 128) {
        length &= 0x7F;
        length <<= 8;
        length |= *cursor++;
    }
    track->noteLength = length;
    return cursor;
}
