#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace scooby::frontend {

// Device slot and connection transport are transient. A USB and Bluetooth
// connection for the same controller family should use the same setup.
enum class PadFamily : uint8_t { none, xbox, dualshock, dualsense, switch_pro, steam_deck, generic, count };
struct PadSetup {
    std::array<int,14> pad;
    int deadzone, sensitivity, rumble;
    bool reverse_ab;

    template<class Settings>
    static PadSetup capture(const Settings& s) {
        return {s.pad,s.deadzone,s.sensitivity,s.rumble,s.reverse_ab};
    }
    template<class Settings>
    void restore(Settings& s) const {
        s.pad=pad;
        s.deadzone=deadzone;
        s.sensitivity=sensitivity;
        s.rumble=rumble;
        s.reverse_ab=reverse_ab;
    }
};

struct PadProfiles {
    // Slot zero stores the shared bindings while family profiles are on.
    // The active setup lives directly in Settings so every existing editor
    // can change it without maintaining a second, stale copy.
    std::array<std::optional<PadSetup>,unsigned(PadFamily::count)> saved{};
    PadFamily active=PadFamily::none;
    PadFamily connected=PadFamily::none;
};

// Returns true on a profile or connection change. A brief disconnect keeps
// the current bindings available for editing, even if slots get renumbered.
template<class Settings>
inline bool select_profile(Settings& s,PadFamily family) {
    auto& bank=s.profiles;
    const bool changed=bank.connected!=family;
    bank.connected=family;
    const auto target=!s.auto_profiles ? PadFamily::none :
        (family==PadFamily::none || !s.device) ? bank.active : family;
    if(target==bank.active)return changed;

    // Adopt existing bindings the first time this option is enabled.
    // Future new families start independently, so an A/B workaround on
    // one controller never changes the buttons on another.
    const bool first=std::none_of(bank.saved.begin(),bank.saved.end(),
                                   [](const auto& entry){return entry.has_value();});
    bank.saved[unsigned(bank.active)]=PadSetup::capture(s);
    auto& next=bank.saved[unsigned(target)];
    if(next)next->restore(s);
    else if(!first)PadSetup::capture(Settings{}).restore(s);
    next.reset();
    bank.active=target;
    return true;
}

template<class Settings>
inline const char* family_name(const Settings& s) {
    switch(s.profiles.connected) {
    case PadFamily::xbox:return "Xbox";
    case PadFamily::dualshock:return "DualShock";
    case PadFamily::dualsense:return "DualSense";
    case PadFamily::switch_pro:return "Switch Pro";
    case PadFamily::steam_deck:return "Steam Deck";
    case PadFamily::generic:return "Generic";
    default:return "Disconnected";
    }
}

// Call with the displayed ID after face_button() has applied the user's
// label order. Return nullptr for controls with the usual platform names.
template<class Settings>
inline const char* pad_icon(const Settings& s,int code) {
    if(!s.pad_icons)return nullptr;
    const auto family=s.profiles.connected;
    if(family==PadFamily::switch_pro) {
        switch(code) {
        case 5:return "+";
        case 6:return "−";
        case 9:return "L";
        case 10:return "R";
        case 17:return "ZL";
        case 18:return "ZR";
        }
    }
    if(family==PadFamily::dualshock || family==PadFamily::dualsense) {
        switch(code) {
        case 5:return "Options";
        case 6:return family==PadFamily::dualsense ? "Create" : "Share";
        case 13:return "×";
        case 14:return "○";
        case 15:return "□";
        case 16:return "△";
        }
    }
    if(family==PadFamily::dualshock || family==PadFamily::dualsense || family==PadFamily::steam_deck) {
        switch(code) {
        case 7:return "L3";
        case 8:return "R3";
        case 9:return "L1";
        case 10:return "R1";
        case 17:return "L2";
        case 18:return "R2";
        }
    }
    return nullptr;
}
} // namespace scooby::frontend
