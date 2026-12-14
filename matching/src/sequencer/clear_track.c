#include "sequence/track.h"

/* Command 0x80 ends the command stream. There is no next byte to read. */
u8 *clear_track(MusicTrack *track, u8 *pc)
{
    track->levelPC = NULL;
    track->pitchPC = NULL;
    track->song = NULL;
    track->effects = NULL;
    track->handle = 0;
    track->pending = NULL;
    return NULL;
}
