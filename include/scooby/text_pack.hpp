#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace scooby::frontend {

// The launcher and the game must accept the same files. Read all records
// before exposing a choice, including the final scene labels. A valid-looking
// header can also be the beginning of a truncated download.
struct TextPack {
    using Line = std::vector<uint16_t>;
    static constexpr uint16_t line_break = 0xffff;
    static constexpr unsigned columns = 48, stride = columns*20, max_glyphs = 2048;
    static constexpr unsigned message_count = 461, prompt_count = 46;
    static constexpr unsigned menu_count = 33, heading_count = 54, scene_count = 21;
    // Both supported cartridges retain 1,929 name and line-break bytes
    // in the scrolling string after the translated headings are removed.
    static constexpr unsigned credit_capacity = 4096, retained_credits = 1929;
    std::vector<uint8_t> widths, pixels;
    std::vector<Line> messages, system, headings, menu;
    std::array<uint16_t,95> ascii{};

    explicit TextPack(const std::filesystem::path& path) {
        auto check = [](bool valid) {
            if (!valid) throw std::runtime_error("Invalid language pack");
        };
        // Even the longest permitted pack is less than one MiB.
        const auto size = std::filesystem::file_size(path);
        check(size >= 8 && size <= 1024*1024);
        std::vector<uint8_t> bytes(static_cast<size_t>(size));
        std::ifstream in(path, std::ios::binary);
        check(in.read(reinterpret_cast<char*>(bytes.data()), std::streamsize(size)) && in.peek() == EOF);
        size_t pos = 0;
        auto half = [&]() {
            check(pos+2 <= bytes.size());
            uint16_t value = uint16_t(bytes[pos] | (bytes[pos+1]<<8));
            pos += 2;
            return value;
        };
        check(half() == 0x3643);
        const unsigned version = half();
        // C6L3 omits unchanged rows. A zero length means to keep the
        // player's own lettering or use the text in their cartridge.
        const bool sparse = version == 0x334c;
        check(version == 0x314c || version == 0x324c || sparse);
        const unsigned count = half();
        check(count >= 2 && count <= max_glyphs && half() == 0);
        check(pos + count*257 <= bytes.size());
        pixels.resize(stride*((count+columns-1)/columns)*18);
        for (unsigned i = 0; i < count; ++i) {
            const uint8_t width = bytes[pos++];
            check(width >= 1 && width <= 16);
            widths.push_back(width);
            const auto dst = i/columns*18*stride + i%columns*20;
            for (unsigned y = 0; y < 16; ++y, pos+=16)
                std::copy_n(bytes.data()+pos,16,pixels.data()+dst+y*stride);
        }
        auto read_lines = [&](std::vector<Line>& lines, unsigned number, bool wrapped = false) {
            for (unsigned i = 0; i < number; ++i) {
                const auto n = half();
                check((n || sparse) && n <= 320);
                auto& line = lines.emplace_back();
                if (!n) continue;
                line.reserve(n);
                for (unsigned j = 0; j < n; ++j) {
                    auto glyph = half();
                    check((wrapped && glyph == line_break) || glyph < count);
                    line.push_back(glyph);
                }
                check(line.front() != 0 && line.back() != 0);
            }
        };
        read_lines(messages,message_count,true);
        if (version != 0x314c) {
            check(half() == prompt_count);
            read_lines(system,prompt_count);
            for (auto& id : ascii) {
                id = half();
                check(id < count);
            }
            check(ascii[0] == 0 && half() == menu_count+heading_count);
            read_lines(menu,menu_count);
            read_lines(headings,heading_count);
            size_t credit_size = retained_credits;
            for (const auto& line : headings) credit_size += line.size();
            check(credit_size <= credit_capacity);
            check(half() == scene_count);
            read_lines(menu,scene_count);
        }
        check(pos == bytes.size());
    }
};

inline bool valid_language_pack(const std::filesystem::path& path) {
    try {
        TextPack pack(path);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
} // namespace scooby::frontend
