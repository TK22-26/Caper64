#pragma once
// BootDevices owns guest AI timing. The output queue never waits for a
// hardware device to consume samples.
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <chrono>

class AudioOutput {
    // At 22,048 Hz each block is about 11.6 ms. Keep the original 3,072-frame
    // startup lead and 8,192-frame ceiling, but hand audio to Windows sooner.
    static constexpr unsigned frames_per_buffer = 256;
    static constexpr unsigned startup_buffers = 12;
    static constexpr unsigned restart_buffers = 4;
    static constexpr unsigned recovery_buffers = 14;
    static constexpr unsigned fade_frames = 64;
    struct Buffer {
        std::array<int16_t, frames_per_buffer * 2> samples{};
        WAVEHDR header{};
        bool prepared = false;
    };
    std::array<Buffer, 32> buffers_{};
    std::array<int16_t, (frames_per_buffer + 1) * 2> pending_{};
    unsigned pending_frames_ = 0, next_ = 0;
    unsigned input_frames_ = frames_per_buffer, start_at_ = startup_buffers;
    unsigned low_blocks_ = 0;
    uint64_t last_underrun_ = 0;
    bool fade_in_ = false;
    HWAVEOUT device_ = nullptr;
    bool failed_ = false, playing_ = false;
    bool paused_ = false;
    unsigned volume_ = 100;
    bool muted_ = false;
    std::chrono::steady_clock::time_point last_submit_{};

    bool check(MMRESULT result, const char* operation) {
        if (result == MMSYSERR_NOERROR) return true;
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
        next_ = pending_frames_ = low_blocks_ = 0;
        input_frames_ = frames_per_buffer;
        start_at_ = startup_buffers;
        last_underrun_ = 0;
        playing_ = fade_in_ = false;
        last_submit_ = {};
        return true;
    }
    unsigned queued_buffers() const {
        unsigned count = 0;
        for (const auto& item : buffers_) count += bool(item.header.dwFlags & WHDR_INQUEUE);
        return count;
    }

    // The AI and the playback device have independent clocks. Let brief
    // scheduling jitter pass untouched. If the lead keeps shrinking or
    // growing, correct it gently without changing the guest clock or DMA.
    void track_lead(unsigned queued) {
        if (queued <= 8) {
            if (low_blocks_ < 5) ++low_blocks_;
            if (low_blocks_ >= 5)
                input_frames_ = frames_per_buffer - (queued == 8 ? 1 : 4);
            return;
        }
        low_blocks_ = 0;
        if (queued < 10 && input_frames_ < frames_per_buffer)
            input_frames_ = frames_per_buffer - 1;
        else if (queued >= 18 || (queued > 14 && input_frames_ > frames_per_buffer))
            input_frames_ = frames_per_buffer + 1;
        else
            input_frames_ = frames_per_buffer;
    }

    void fill(Buffer& buffer) {
        auto& out = buffer.samples;
        if (pending_frames_ == frames_per_buffer) {
            std::copy_n(pending_.begin(), out.size(), out.begin());
        } else {
            // Keep both endpoints and the same fractional position on both
            // channels. Signed weights keep negative samples in range.
            constexpr int scale = frames_per_buffer - 1;
            for (int i = 0; i < scale; ++i) {
                const int position = i * (int(pending_frames_) - 1);
                const int source = position / scale;
                const int fraction = position % scale;
                for (int ch = 0; ch < 2; ++ch) {
                    const int a = pending_[2 * source + ch];
                    const int b = pending_[2 * source + ch + 2];
                    out[2 * i + ch] = int16_t((a * (scale - fraction) + b * fraction) / scale);
                }
            }
            out[2 * scale] = pending_[2 * pending_frames_ - 2];
            out[2 * scale + 1] = pending_[2 * pending_frames_ - 1];
        }
        // A real outage can leave a nonzero sample on the first frame back.
        if (fade_in_) {
            for (unsigned i = 0; i < fade_frames; ++i)
                for (unsigned ch = 0; ch < 2; ++ch) {
                    auto& v = out[2 * i + ch];
                    v = int16_t(int(v) * int(i) / int(fade_frames - 1));
                }
            fade_in_ = false;
        }
    }

    void submit() {
        const auto now = std::chrono::steady_clock::now();
        const auto queued = queued_buffers();
        if (playing_ && !queued) {
            const auto gap = last_submit_.time_since_epoch().count() ?
                std::chrono::duration_cast<std::chrono::microseconds>(now - last_submit_).count() : 0;
            ++underruns;
            std::fprintf(stderr, "Audio output underrun at frame %llu (signal=%llu, submit gap=%lld us).\n",
                         offered_frames, nonzero_frames, static_cast<long long>(gap));
            if (check(waveOutPause(device_), "rebuffer")) {
                playing_ = false;
                // Recover quickly from one interruption. After closely spaced
                // stalls, build a little more lead than at startup.
                start_at_ = last_underrun_ && offered_frames - last_underrun_ < 5ull * rate
                    ? recovery_buffers : restart_buffers;
                last_underrun_ = offered_frames;
                fade_in_ = true;
                low_blocks_ = 0;
            }
        }
        last_submit_ = now;
        auto& buffer = buffers_[next_];
        if (buffer.header.dwFlags & WHDR_INQUEUE) {
            dropped_frames += pending_frames_;
            pending_frames_ = 0;
            return;
        }
        fill(buffer);
        if (!check(waveOutWrite(device_, &buffer.header, sizeof(WAVEHDR)), "write")) {
            dropped_frames += pending_frames_;
            pending_frames_ = 0;
            return;
        }
        pending_frames_ = 0;
        next_ = (next_ + 1) % buffers_.size();
        if (!paused_ && !playing_ && queued + 1 >= start_at_) {
            playing_ = check(waveOutRestart(device_), "start");
            start_at_ = startup_buffers;
        }
        if (playing_) track_lead(queued);
    }
public:
    uint64_t offered_frames = 0, nonzero_frames = 0, dropped_frames = 0, underruns = 0;
    unsigned rate = 0, errors = 0;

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
            if (paused) {
                check(waveOutPause(device_), "launcher pause");
                playing_ = false;
            } else {
                // Rebuild a small lead before restarting a paused device. A
                // resolution/window change can make the first GPU frame slow.
                playing_ = queued_buffers() >= start_at_ && check(waveOutRestart(device_), "launcher resume");
            }
        }
        // An intentional pause is not an output scheduling gap.
        last_submit_={};
    }

    void push(uint32_t stereo, unsigned dacrate) {
        ++offered_frames;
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
        if (++pending_frames_ == input_frames_) submit();
    }
    void close() {
        if (!device_) return;
        if (dropped_frames || underruns)
            std::fprintf(stderr, "Audio output at %u Hz: %llu underruns, %llu dropped frames.\n",
                         rate, underruns, dropped_frames);
        check(waveOutReset(device_), "reset");
        for (auto& buffer : buffers_) if (buffer.prepared) {
            if (check(waveOutUnprepareHeader(device_, &buffer.header, sizeof(WAVEHDR)), "unprepare")) buffer.prepared = false;
        }
        if (check(waveOutClose(device_), "close")) device_ = nullptr;
        pending_frames_ = 0;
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
