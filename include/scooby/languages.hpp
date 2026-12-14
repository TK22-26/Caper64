#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include "text_pack.hpp"
#include <string>
#include <string_view>

namespace scooby::frontend {
// Indices cross the game / renderer boundary. Profiles store stable language codes.
inline constexpr std::array<const char*,10> language_codes{
    "en", "zh-Hans", "ru", "es", "pt-BR", "de", "ja", "fr", "pl", "ko"
};
inline constexpr std::array<const char*,10> language_names{
    "English", "简体中文", "Русский", "Español", "Português (Brasil)", "Deutsch",
    "日本語", "Français", "Polski", "한국어"
};
inline int language_index(std::string_view code) {
    for(size_t i=0;i<language_codes.size();++i)
        if(code==language_codes[i]) return int(i);
    return 0;
}
// Skip partial downloads. The game verifies all records against the player's
// cartridge and passes its stricter mask to the live settings panel.
inline uint32_t language_mask(const std::filesystem::path& root) {
    uint32_t mask=1;
    for(unsigned i=1;i<language_codes.size();++i) {
        const auto path=root/"languages"/(std::string(language_codes[i])+".c64lang");
        std::error_code error;
        if(!std::filesystem::is_regular_file(path,error)) continue;
        if(valid_language_pack(path)) mask|=1u<<i;
    }
    return mask;
}
inline int installed_language(int requested,uint32_t mask) {
    return requested>0 && unsigned(requested)<language_codes.size() && (mask&(1u<<requested)) ? requested : 0;
}
} // namespace scooby::frontend
