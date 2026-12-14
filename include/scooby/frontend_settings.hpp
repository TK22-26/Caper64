#pragma once
#include <array>
#include <cstdint>
#include "languages.hpp"
#include "pad_profiles.hpp"

namespace scooby::frontend {
inline constexpr unsigned action_count = 18;
inline constexpr std::array<const char*, action_count> action_names{
    "A", "B", "Z", "Start", "L", "R", "C up", "C down", "C left", "C right",
    "D-pad up", "D-pad down", "D-pad left", "D-pad right", "Stick up", "Stick down", "Stick left", "Stick right"};
inline constexpr std::array<uint16_t, 14> n64_buttons{
    0x8000,0x4000,0x2000,0x1000,0x20,0x10,8,4,2,1,0x800,0x400,0x200,0x100};

// Configuration uses virtual key and XInput numbers on both platforms.
struct Settings {
    int resolution = 0; // Original, automatic, then manual scale.
    int filtering = 0; // Anti-aliased pixel scaling, bilinear or nearest.
    int volume = 100, muted = 0;
    int device = -1; // First pad, keyboard only (0), or a numbered pad (1..4).
    int deadzone = 20;
    std::array<int, action_count> keys{'J','K',32,13,'Q','E',38,40,37,39,'I','M','U','O','W','S','A','D'};
    // 1..16 button bits, 17/18 triggers, 19..22 right-stick directions.
    std::array<int, 14> pad{13,14,18,5,9,10,19,20,21,22,1,2,3,4};
    // Some drivers expose the bottom button as A even when it is marked B.
    // Keep raw bindings stable. This conversion works in both directions.
    bool reverse_ab = false;

    // A missing enhancement key preserves Classic behavior on older profiles.
    bool backups=false, auto_profiles=false, pad_icons=false;
    int language=0, aspect=0, refresh=0, upscaler=0;
    int sensitivity=100, rumble=0;
    PadProfiles profiles{};
    int face_button(int code) const {
        return reverse_ab && (code==13 || code==14) ? 27-code : code;
    }
    void reset_pad() {
        const Settings defaults;
        pad=defaults.pad;
        for(auto& code:pad)code=face_button(code);
        deadzone=defaults.deadzone;
        sensitivity=defaults.sensitivity;
    }
};
// 0 is native, 1 follows the display, 2 requests the separate DLSS path.
// Explicit rates and display matching use RT64 interpolation exclusively.
inline constexpr int dlss_frame_generation = 2;
inline constexpr std::array<int,9> refresh_rates{0,1,60,90,120,144,165,240,dlss_frame_generation};
inline bool interpolate(const Settings& s) {
    return s.refresh != 0 && s.refresh != dlss_frame_generation;
}
inline bool valid(const Settings& s) {
    if(unsigned(s.language)>=language_codes.size() || unsigned(s.aspect)>5 ||
       unsigned(s.upscaler)>1 || s.sensitivity<50 || s.sensitivity>150 || unsigned(s.rumble)>100) return false;
    bool supported=false;
    for(int rate:refresh_rates) if(s.refresh==rate) supported=true;
    if(!supported) return false;
    if(s.resolution<0 || s.resolution>6 || s.filtering<0 || s.filtering>2 || s.volume<0 || s.volume>100 ||
       s.muted<0 || s.muted>1 || s.device< -1 || s.device>4 || s.deadzone<5 || s.deadzone>40) return false;
    for(auto k:s.keys) if(k<0 || k>255 || k==27 || k==121 || k==122) return false;
    for(auto p:s.pad) if(p<0 || p>22) return false;
    return true;
}
} // namespace scooby::frontend
