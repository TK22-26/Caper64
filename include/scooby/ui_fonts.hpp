#pragma once
#include "imgui/imgui.h"
#include <stdexcept>

namespace scooby::ui {
// Keep the interface typeface for its original characters. The small, bundled
// fallback covers the complete menus, including the language names in their
// own scripts. Both faces live for the life of the atlas and load only once.
inline void load_fonts(ImGuiIO& io) {
    static const unsigned char fredoka[] = {
#include "fredoka.inc"
    };
    static const unsigned char fallback[] = {
#include "caper_fallback.inc"
    };
    ImFontConfig font;
    font.FontDataOwnedByAtlas = false;
    font.OversampleH = font.OversampleV = 2;
    if (!io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(fredoka), sizeof(fredoka), 38, &font))
        throw std::runtime_error("Could not open the menu font");

    // Only glyphs present in the subset consume atlas space.
    static const ImWchar ranges[] = { 0x20, 0xffef, 0 };
    font.MergeMode = true;
    font.OversampleH = font.OversampleV = 1;
    if (!io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(fallback), sizeof(fallback), 38, &font, ranges))
        throw std::runtime_error("Could not open the multilingual menu font");
}
} // namespace scooby::ui
