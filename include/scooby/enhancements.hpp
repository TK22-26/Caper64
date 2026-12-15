#pragma once
#include "frontend_settings.hpp"
#include <atomic>
#include <filesystem>

namespace scooby::frontend {
// Shared by the desktop settings and the controller overlay. The operating
// system's output size, render scale, camera shape and timing are independent.
inline constexpr std::array<const char*,3> window_labels{"Windowed","Borderless","Fullscreen"};
inline constexpr std::array<const char*,6> aspect_labels{"Original (4:3)","16:9","16:10","21:9","32:9","Match display"};
inline constexpr char aspect_warning[] =
    "Widescreen breaks geometry in some scenes. Use Original (4:3) to avoid this.";
inline constexpr std::array<const char*,9> refresh_labels{
    "Original","Match display","60 FPS","90 FPS","120 FPS","144 FPS","165 FPS","240 FPS","DLSS Frame Generation"};
static_assert(refresh_rates.size()==refresh_labels.size());

enum class FrameGeneration { unavailable, scheduling_off, missing_runtime, available, restart, ready };
inline std::atomic<FrameGeneration> frame_generation{FrameGeneration::unavailable};
#ifdef CAPER_HAS_DLSSG
FrameGeneration probe_frame_generation(const std::filesystem::path& renderer_dir) noexcept;
#endif

inline int refresh_choice_count(const Settings& current) {
    const auto status = frame_generation.load();
    const bool offer = status == FrameGeneration::available || status == FrameGeneration::restart ||
                       status == FrameGeneration::ready;
    // Keep an existing selection visible on another PC so it can be changed.
    return int(refresh_labels.size()) - int(!offer && current.refresh != dlss_frame_generation);
}
inline const char* frame_generation_hint() {
    switch(frame_generation.load()) {
    case FrameGeneration::scheduling_off: return "Hardware-accelerated GPU scheduling is off in Windows.";
    case FrameGeneration::missing_runtime: return "Install the NVIDIA Streamline runtime to use frame generation.";
    case FrameGeneration::restart:
    case FrameGeneration::available: return "Restart the game to enable frame generation.";
    case FrameGeneration::ready: return "Frame generation pauses in menus and during scene changes.";
    default: return "DLSS is unavailable. The game is using its original frame rate.";
    }
}
inline constexpr std::array<const char*,2> upscaler_labels{"Off","AMD FSR 1"};
inline constexpr std::array<const char*,9> enhancement_labels{
    "Language","Aspect ratio","High refresh rate","Upscaling","Save backups",
    "Controller profiles","Button icons","Vibration","Restore Classic defaults"
};
inline void restore_classic(Settings& s) {
    s.auto_profiles=false;
    select_profile(s,s.profiles.connected);
    s.backups=s.pad_icons=false;
    s.language=s.aspect=s.refresh=s.upscaler=s.rumble=0;
    s.sensitivity=100;
}
} // namespace scooby::frontend
