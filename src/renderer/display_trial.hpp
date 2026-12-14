#pragma once
#include "scooby/preferences.hpp"
#include "scooby/display_sizes.hpp"

namespace caper {
// An accepted OS mode can still leave a monitor blank. Only a new custom
// fullscreen resolution needs confirmation. A normal F11 toggle is instant.
struct DisplayTrial {
    using Preferences = scooby::launcher::Preferences;
    uint64_t deadline = 0;
    int previous_mode = 0, previous_width = 0, previous_height = 0;
    bool opened_menu = false;
    bool active() const { return deadline != 0; }
    int seconds(uint64_t now) const {
        return now < deadline ? int((deadline - now + 999) / 1000) : 0;
    }
    static int size(const Preferences& p) {
        return scooby::frontend::dimensions(p.display_width, p.display_height);
    }
    void start(const Preferences& current, const Preferences& previous, uint64_t now, bool in_menu) {
        if (current.window_mode() != 2 || !current.display_width || current.display_fallback ||
            size(current) == current.verified_display || active()) return;
        previous_mode = previous.window_mode();
        const bool different = size(current) != size(previous);
        previous_width = different ? previous.display_width : 0;
        previous_height = different ? previous.display_height : 0;
        deadline = now + 15000;
        opened_menu = !in_menu;
    }
    // Do not roll back unrelated edits or the player's save data.
    void revert(Preferences& p) const {
        p.window_mode(previous_mode);
        p.display_width = previous_width;
        p.display_height = previous_height;
        p.display_fallback = false;
    }
    void finish(Preferences& p, bool keep) {
        if (!active()) return;
        if (keep) p.verified_display = size(p);
        else revert(p);
        deadline = 0;
    }
};
} // namespace caper
