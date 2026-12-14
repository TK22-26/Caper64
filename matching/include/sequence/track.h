#ifndef CAPER_TRACK_H
#define CAPER_TRACK_H

#include "common.h"
#include "sequence/bank.h"
#include "sdk/mixer.h"

/* The bytecode reader returns the address of the next operand. Playback
 * state and four levels of saved loop state share one 0x13C-byte slot. */
typedef struct {
    u32 reserved00;
    s32 streamCount;
    u32 flags;
    u8 **streams;
    u8 **levels;
    u8 **pitches;
    u8 *envelopes;
    u8 *curves;
    u16 *detail;
    u8 *control;
    s32 relocated;
} SongInfo;

typedef MixerVoice SequenceVoice;

typedef struct MusicTrack {
    u32 status;
    u8 *pc;
    void *pending;
    s32 clock;
    s32 fade;
    s32 levelClock;
    s32 pitchClock;
    s32 fadeLength;
    f32 vibratoDepth;
    f32 pitch;
    f32 previousPitch;
    f32 frequency;
    f32 tuning;
    u8 *pitchPC;
    u8 *levelPC;
    u32 noteEnd;
    u32 panSource;
    s32 handle;
    s32 priority;
    f32 previousFrequency;
    f32 heldFrequency;
    u32 envelopeTime;
    f32 decayRate;
    f32 sustainRate;
    f32 releaseRate;
    s32 attackRate;
    f32 modulation;
    f32 pitchScale;
    f32 basePitch;
    SongInfo *song;
    SequenceTable *effects;
    SoundBank *source;
    u8 *start;
    u8 *curve;
    u8 *pitchStart;
    u8 *levelStart;
    f32 fineTune;
    u32 panOrigin;
    s16 tempoScale;
    u16 duration;
    u16 tempo;
    s16 volume;
    u16 lastVolume;
    u16 levelStep;
    u16 pitchStep;
    u16 sample;
    u16 baseTempo;
    u16 elapsed;
    u16 noteLength;
    u16 instrument;
    s16 balance;
    u16 largeOffset;
    u16 smallOffset;
    u8 vibratoDelay;
    u8 notePending;
    u8 holdPitch;
    u8 note;
    u8 paramPending;
    u8 velocity;
    u8 level;
    u8 pan;
    u8 lastPan;
    u8 attack;
    u8 decay;
    u8 sustain;
    u8 release;
    u8 envelopeStage;
    u8 decayLevel;
    u8 attackLevel;
    u8 decayTime;
    u8 sustainTime;
    u8 releaseTime;
    u8 active;
    u8 paramCA;
    u8 effectMix;
    u8 lastEffectMix;
    u8 releaseStart;
    u8 sweep;
    u8 sweepStep;
    u8 sweepTicks;
    s8 pitchOffset;
    u8 override;
    u8 overrideValue;
    u8 panStep;
    u8 vibratoPeriod;
    u8 flagD6;
    u8 flagD7;
    u8 sweepStart;
    u8 panIndex;
    u8 panDirection;
    u8 loopDepth;
    f32 vibratoRate;
    u8 *loopPC[4];
    u8 *loopLevelPC[4];
    u8 *loopPitchPC[4];
    u16 loopLevelStep[4];
    u16 loopPitchStep[4];
    u8 repeat[4];
    u8 loopLevel[4];
    f32 loopPitch[4];
    u32 reserved138;
} MusicTrack;

typedef char TrackSizeCheck[sizeof(MusicTrack) == 0x13C ? 1 : -1];

typedef u8 *TrackCommand(MusicTrack *track, u8 *pc);
extern TrackCommand clear_track, track_instrument, track_hold_pitch, track_release_pitch;
extern TrackCommand read_gain_envelope, set_music_tempo, track_large_offset;
extern TrackCommand track_small_offset, vibrato_up, vibrato_down, track_clear_modulation;
extern TrackCommand track_length, track_mark_note, track_note, track_mark_parameter;
extern TrackCommand retune_track, music_load_envelope, track_enable_d6, track_disable_d6;
extern TrackCommand track_enable_d7, track_disable_d7, track_loop_start, track_loop_end;
extern TrackCommand track_sweep_settings, track_stop_sweep, track_enable_override;
extern TrackCommand track_disable_override, track_override_value, track_pan, track_skip_pair;
extern TrackCommand track_select_curve, track_clear_curve, track_skip_byte, track_jump;
extern TrackCommand track_parameter_ca, track_vary_note, track_vary_level, track_vary_pan;
extern TrackCommand track_level, spawn_child_track, scale_pitch_curve, track_pan_step;
extern TrackCommand track_effect_index, track_emit_event, track_clear_length;

extern TrackCommand *gTrackCommandHandlers[45];
extern s32 gTrackCapacity;
extern SequenceVoice *gSequenceVoices;
extern MusicTrack *gMusicTracks;
extern MusicTrack *gFirstVoiceTrack;
extern s32 gMusicTicksPerSecond;
extern s32 gMusicTickMicroseconds;
extern s32 gNextAudioHandle;
extern s32 gTrackRandomState;

s32 random_track_variation(s32 range);
void reset_track_state(MusicTrack *track);
s32 choose_track_slot(SongInfo *song, s32 index);
void music_read_note(MusicTrack *track, s32 index);
void key_on_track(MusicTrack *track, s32 index);
void tick_level_curve(MusicTrack *track);
void tick_pitch_curve(MusicTrack *track);
void tick_envelope(MusicTrack *track);
void tick_pan_sweep(MusicTrack *track);
f32 track_vibrato(MusicTrack *track);
f32 tick_pitch_switch(MusicTrack *track);
void update_track_pitch(MusicTrack *track, s32 index, f32 offset);
void update_track_mix(MusicTrack *track, s32 index);
void set_voice_effect_mix(SequenceVoice *voice, u8 mix);
void begin_envelope(MusicTrack *track);
void reset_pan_sweep(MusicTrack *track);
s32 start_sample_track(MusicTrack *track, SequenceTable *table, s32 sample,
                       s32 volume, s32 pan, s32 priority);
void change_voice_flags(s32 handle, u32 mask, u32 bits);
s32 request_effect_track(SequenceTable *table, s32 effect, s32 volume, s32 pan, s32 limit);
f32 sine_single(f32 phase);
f32 pitch_ratio(f32 octaves);
void set_voice_volume(SequenceVoice *voice, s16 volume, s32 time);
void set_voice_pan(SequenceVoice *voice, u8 pan);
void set_voice_pitch(SequenceVoice *voice, f32 pitch);
void stop_mixer_voice(SequenceVoice *voice);
void start_mixer_voice(SequenceVoice *voice, void *sample);

s32 music_tick(AudioPlayer *player);

#endif
