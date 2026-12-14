#include "sequence/track.h"

typedef void (*TrackCallback)(s32 handle, s32 event);

u8 *track_emit_event(MusicTrack *track, u8 *pc)
{
    u8 event = *pc++;
    u32 length = *pc++;

    if (length & 0x80) {
        /* The callback consumes only the event. Skip both bytes of a long operand. */
        length = ((length & 0x7F) << 8) | *pc++;
    }
    if ((track->status & 3) == 2 && gSequenceCallback) {
        ((TrackCallback)gSequenceCallback)(track->handle, event);
    }
    return pc;
}
