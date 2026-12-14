#include "common.h"
#include "sequence/envelope.h"

u8 *music_load_envelope(MusicTrack *track, u8 *pc)
{
    s32 index = *pc++;

    if (index & 0x80) {
        index &= 0x7F;
        index <<= 8;
        index |= *pc++;
    }
    read_track_envelope(track, track->song->envelopes + index * 7);
    return pc;
}
