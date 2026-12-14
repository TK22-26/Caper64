#include "sequence/track.h"

u8 *track_mark_note(MusicTrack *track, u8 *cursor)
{
    track->notePending = 1;
    return cursor;
}
