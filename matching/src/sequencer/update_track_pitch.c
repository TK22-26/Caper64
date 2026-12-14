#include "sequence/track.h"

void update_track_pitch(MusicTrack *track, s32 voice, f32 offset)
{
    f32 value = track->frequency;
    s32 hold = track->holdPitch;

    if (hold) {
        if (track->holdPitch < track->elapsed) {
            track->heldFrequency = value;
        } else {
            value = track->previousFrequency +
                (value - track->previousFrequency) / hold * track->elapsed;
            track->heldFrequency = value;
        }
    }
    value += offset + track->pitch;
    if (value != track->previousPitch) {
        track->previousPitch = value;
        value = pitch_ratio(value * (1.0 / 12.0));
        if (value > 2.0) {
            value = 2.0f;
        }
        set_voice_pitch(&gSequenceVoices[voice], value);
    }
}
