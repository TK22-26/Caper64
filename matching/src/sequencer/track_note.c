#include "sequence/track.h"

u8 *track_note(MusicTrack *track, u8 *cursor)
{
    track->note = *cursor++;
    return cursor;
}
