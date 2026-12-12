#pragma once
// BootDevices owns guest AI timing. The output queue never waits for a
// hardware device to consume samples.
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <chrono>

class AudioOutput {
    static constexpr unsigned frames_per_buffer = 1024;
    struct Buffer {
        std::array<int16_t, frames_per_buffer * 2> samples{};
        WAVEHDR header{};
        bool prepared = false;
    };
    std::array<Buffer, 8> buffers_{};
    std::array<int16_t, frames_per_buffer * 2> pending_{};
    unsigned pending_frames_ = 0, next_ = 0, queued_since_open_ = 0;
    HWAVEOUT device_ = nullptr;
    bool failed_ = false, playing_ = false;
    bool paused_ = false;
    unsigned volume_ = 100;
    bool muted_ = false;
    std::chrono::steady_clock::time_point last_submit_{};

    bool check(MMRESULT result, const char* operation) {
        if (result == MMSYSERR_NOERROR) return true;
        last_error = result;
        ++errors;
        failed_ = true;
        std::fprintf(stderr, "Audio output unavailable: %s returned %u.\n", operation, result);
        return false;
    }
    bool open(unsigned sample_rate) {
        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 2;
        format.nSamplesPerSec = sample_rate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = 4;
        format.nAvgBytesPerSec = sample_rate * 4;
        if (!check(waveOutOpen(&device_, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL), "open")) return false;
        ++opens;
        rate = sample_rate;
        set_volume(volume_,muted_);
        if (!check(waveOutPause(device_), "pause")) return false;
        for (auto& buffer : buffers_) {
            buffer.header = {};
            buffer.header.lpData = reinterpret_cast<LPSTR>(buffer.samples.data());
            buffer.header.dwBufferLength = sizeof(buffer.samples);
            if (!check(waveOutPrepareHeader(device_, &buffer.header, sizeof(WAVEHDR)), "prepare")) return false;
            buffer.prepared = true;
        }
        next_ = queued_since_open_ = 0;
        playing_ = false;
        return true;
    }
    void submit() {
        const auto now=std::chrono::steady_clock::now();
        if(last_submit_.time_since_epoch().count()) {
            const auto gap=uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(now-last_submit_).count());
            if(gap>max_submit_gap_us) max_submit_gap_us=gap;
            if(nonzero_frames && gap>max_submit_gap_after_signal_us) max_submit_gap_after_signal_us=gap;
        }
        last_submit_=now;
        unsigned queued=0;
        for(const auto& item:buffers_) queued+=bool(item.header.dwFlags&WHDR_INQUEUE);
        if(playing_ && !queued) {
            if(!underruns) first_underrun_frame=offered_frames;
            ++underruns;
            if(nonzero_frames) ++underruns_after_signal;
            std::fprintf(stderr,"Audio output underrun at frame %llu (signal=%u).\n",offered_frames,nonzero_frames);
            // Recover the original queue lead after starvation (including
            // silent startup). Otherwise playback stays only one block ahead.
            if(check(waveOutPause(device_),"rebuffer")) {playing_=false;queued_since_open_=0;}
        }
        auto& buffer = buffers_[next_];
        if (buffer.header.dwFlags & WHDR_INQUEUE) {
            dropped_frames += pending_frames_;
            pending_frames_ = 0;
            return;
        }
        buffer.samples = pending_;
        if (!check(waveOutWrite(device_, &buffer.header, sizeof(WAVEHDR)), "write")) {
            dropped_frames += pending_frames_;
            pending_frames_ = 0;
            return;
        }
        submitted_frames += pending_frames_;
        pending_frames_ = 0;
        next_ = (next_ + 1) % buffers_.size();
        ++queued_since_open_;
        // Three initial buffers leave room for ordinary host scheduling jitter.
        if (!paused_ && !playing_ && queued_since_open_ >= 3) playing_ = check(waveOutRestart(device_), "start");
    }
public:
    uint64_t offered_frames = 0, submitted_frames = 0, dropped_frames = 0, device_frames = 0;
    uint64_t underruns = 0, max_submit_gap_us = 0;
    uint64_t underruns_after_signal = 0, max_submit_gap_after_signal_us = 0;
    uint64_t first_underrun_frame = 0, first_nonzero_frame = 0;
    unsigned rate = 0, opens = 0, errors = 0, last_error = 0, nonzero_frames = 0;
    bool clean_shutdown = false;

    void set_volume(unsigned percent,bool muted) {
        volume_=percent>100?100:percent;muted_=muted;
        if(device_) {
            const DWORD level=muted_?0:(volume_*65535u/100u);
            check(waveOutSetVolume(device_,level|(level<<16)),"volume");
        }
    }
    void pause(bool paused) {
        if(paused==paused_) return;
        paused_=paused;
        if(device_) {
            if(paused) check(waveOutPause(device_),"launcher pause");
            else {
                // Rebuild a small lead before restarting a paused device. A
                // resolution/window change can make the first GPU frame slow.
                unsigned queued=0;
                for(const auto& buffer:buffers_) queued+=bool(buffer.header.dwFlags&WHDR_INQUEUE);
                queued_since_open_=queued;
                playing_=queued>=3 && check(waveOutRestart(device_),"launcher resume");
            }
        }
        // An intentional pause is not an output scheduling gap.
        last_submit_={};
    }

    void push(uint32_t stereo, unsigned dacrate) {
        ++offered_frames;
        if(stereo && !nonzero_frames) first_nonzero_frame=offered_frames-1;
        nonzero_frames += stereo != 0;
        if (failed_) { ++dropped_frames; return; }
        // These recognized inputs are NTSC. Round only the host device rate;
        // the guest's exact fractional AI clock is unchanged.
        const unsigned divisor = dacrate + 1;
        const unsigned sample_rate = (48681812u + divisor / 2) / divisor;
        if (sample_rate < 8000 || sample_rate > 96000) {
            check(WAVERR_BADFORMAT, "sample rate");
            ++dropped_frames;
            return;
        }
        if (device_ && rate != sample_rate) close();
        if (failed_) { ++dropped_frames; return; }
        if (!device_ && !open(sample_rate)) { ++dropped_frames; return; }
        pending_[pending_frames_ * 2] = static_cast<int16_t>(stereo >> 16);
        pending_[pending_frames_ * 2 + 1] = static_cast<int16_t>(stereo);
        if (++pending_frames_ == frames_per_buffer) submit();
    }
    void close() {
        if (!device_) return;
        MMTIME position{};
        position.wType = TIME_SAMPLES;
        if (waveOutGetPosition(device_, &position, sizeof(position)) == MMSYSERR_NOERROR && position.wType == TIME_SAMPLES)
            device_frames += position.u.sample;
        check(waveOutReset(device_), "reset");
        for (auto& buffer : buffers_) if (buffer.prepared) {
            if (check(waveOutUnprepareHeader(device_, &buffer.header, sizeof(WAVEHDR)), "unprepare")) buffer.prepared = false;
        }
        if (check(waveOutClose(device_), "close")) device_ = nullptr;
        pending_frames_ = 0;
        clean_shutdown = device_ == nullptr && errors == 0;
    }
    ~AudioOutput() { close(); }
};
#else
#include <SDL_audio.h>
#include <SDL.h>
#include <array>
#include <cstdint>
#include <cstdio>

class AudioOutput {
    static constexpr unsigned frames = 1024;
    std::array<int16_t, frames * 2> pending_{};
    unsigned count_ = 0, rate_ = 0, volume_ = 100;
    SDL_AudioDeviceID device_ = 0;
    bool initialized_ = false, playing_ = false, paused_ = false;

    void fail(const char* operation) {
        ++errors;
        std::fprintf(stderr, "Audio %s failed: %s\n", operation, SDL_GetError());
    }
    void open(unsigned rate) {
        if (!initialized_) {
            if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return fail("initialization");
            initialized_ = true;
        }
        SDL_AudioSpec desired{};
        desired.freq = int(rate);
        desired.channels = 2;
        desired.format = AUDIO_S16SYS;
        desired.samples = frames;
        // Ask SDL to convert to the hardware format when necessary.
        device_ = SDL_OpenAudioDevice(nullptr, 0, &desired, nullptr, 0);
        if (!device_) return fail("open");
        rate_ = rate;
    }
    void submit() {
        count_ = 0;
        const auto queued = SDL_GetQueuedAudioSize(device_);
        if (playing_ && queued == 0) {
            SDL_PauseAudioDevice(device_, 1);
            playing_ = false;
        }
        // Mirror the Windows three-block start and eight-block queue limit.
        if (queued + sizeof(pending_) > 8 * sizeof(pending_)) return;
        if (SDL_QueueAudio(device_, pending_.data(), sizeof(pending_)) != 0) return fail("queue");
        if (!paused_ && !playing_ && queued + sizeof(pending_) >= 3 * sizeof(pending_)) {
            SDL_PauseAudioDevice(device_, 0);
            playing_ = true;
        }
    }
public:
    unsigned errors = 0;
    void set_volume(unsigned percent, bool muted) {
        volume_ = muted ? 0 : (percent > 100 ? 100 : percent);
    }
    void pause(bool paused) {
        paused_ = paused;
        if (!device_) return;
        playing_ = !paused && SDL_GetQueuedAudioSize(device_) >= 3 * sizeof(pending_);
        SDL_PauseAudioDevice(device_, playing_ ? 0 : 1);
    }
    void push(uint32_t stereo, unsigned dacrate) {
        if (errors) return;
        const unsigned divisor = dacrate + 1;
        const unsigned rate = (48681812u + divisor / 2) / divisor;
        if (rate < 8000 || rate > 96000) {
            ++errors;
            std::fprintf(stderr, "Unsupported audio rate %u\n", rate);
            return;
        }
        if (device_ && rate_ != rate) close();
        if (!device_) open(rate);
        if (!device_) return;
        pending_[2 * count_] = int16_t(int16_t(stereo >> 16) * int(volume_) / 100);
        pending_[2 * count_ + 1] = int16_t(int16_t(stereo) * int(volume_) / 100);
        if (++count_ == frames) submit();
    }
    void close() {
        if (device_) SDL_CloseAudioDevice(device_);
        if (initialized_) SDL_QuitSubSystem(SDL_INIT_AUDIO);
        device_ = 0;
        initialized_ = playing_ = false;
        count_ = 0;
    }
    ~AudioOutput() { close(); }
};
#endif
