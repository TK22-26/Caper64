#include "language.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace caper {
namespace {
using Line = std::vector<uint16_t>;
constexpr uint16_t line_break = 0xffff;
constexpr size_t entry_count = 461;
constexpr uint32_t atlas = 0x80700000, dialogue = 0x807e0000, label = 0x807f0000;
constexpr uint32_t metrics = 32, encoded = 0x1400;
constexpr unsigned columns = 48, stride = columns * 20;
constexpr uint32_t mask = 0x1fffffff;

void check(bool ok) {
    if (!ok) throw std::runtime_error("Invalid text pack or cartridge index");
}

struct Reader {
    std::ifstream in;
    uint8_t byte() {
        int c = in.get();
        check(c != EOF);
        return static_cast<uint8_t>(c);
    }
    uint16_t half() {
        unsigned lo = byte();
        return uint16_t(lo | (unsigned(byte()) << 8));
    }
};

struct Guest {
    uint8_t* ram;
    void byte(uint32_t p, unsigned value) const { ram[(p & mask) ^ 3] = uint8_t(value); }
    void word(uint32_t p, uint32_t value) const { std::memcpy(ram + (p & mask), &value, 4); }
    uint32_t word(uint32_t p) const {
        uint32_t value;
        std::memcpy(&value, ram + (p & mask), 4);
        return value;
    }
    std::string text(uint32_t p) const {
        std::string s;
        p &= mask;
        while (p < 0x800000 && s.size() < 1024) {
            auto c = ram[p++ ^ 3];
            if (!c) return s;
            s += char(c);
        }
        return {};
    }
};

struct Translation {
    uint32_t offset;
    std::string english;
    Line glyphs;
};

struct Language {
    std::vector<Translation> rows;
    std::map<std::string, size_t> by_text;
    std::map<uint32_t, size_t> looked_up;
    std::vector<uint8_t> widths;
    std::vector<uint8_t> pixels;
    uint32_t shift = 0;
    bool ready = false, blocked = false;

    // The supported USA revisions have byte-identical banks. Use the keys in
    // each player's ROM to bind a pack to the original, case-sensitive order.
    void index(std::span<const uint8_t> cart) {
        check(cart.size() == 0x1000000 && cart[0x3f] <= 1);
        shift = cart[0x3f] ? 0 : 96;
        const uint32_t boundaries[] = {0xa49950, 0xa50a20, 0xa51dd0, 0xa529f0};
        for (int i = 0; i < 3; i++) {
            auto bank = cart.subspan(boundaries[i] + 96 - shift, boundaries[i+1] - boundaries[i]);
            auto be = [bank](uint32_t at) {
                check(at <= bank.size() - 4);
                return (uint32_t(bank[at]) << 24) | (uint32_t(bank[at+1]) << 16) |
                       (uint32_t(bank[at+2]) << 8) | bank[at+3];
            };
            auto string_at = [bank](uint32_t at) {
                check(at >= 8 && at < bank.size());
                const char* p = reinterpret_cast<const char*>(bank.data()+at);
                const auto* end = static_cast<const char*>(std::memchr(p, 0, bank.size()-at));
                check(end && end > p);
                return std::string(p, end);
            };
            const auto count = be(0), table = be(4), entries = be(table);
            check(count == (i ? 59u : 345u) && be(table+4) == count && entries <= bank.size()-count*8);
            std::map<std::string, uint32_t> keys;
            for (unsigned j = 0; j < count; ++j) {
                auto key = string_at(be(entries+8*j));
                if (key != "DUMMY" && key != "CREDITS")
                    check(keys.emplace(key, be(entries+8*j+4)).second);
            }
            for (const auto& [key, offset] : keys) {
                auto english = string_at(offset);
                by_text.emplace(english, rows.size());
                rows.push_back({offset, std::move(english), {}});
            }
        }
        check(rows.size() == entry_count);
    }

    void read(const std::filesystem::path& path) {
        Reader r{std::ifstream(path, std::ios::binary)};
        check(r.half() == 0x3643 && r.half() == 0x314c);
        const unsigned count = r.half();
        check(count >= 2 && count <= 2048 && r.half() == 0);
        pixels.resize(stride * ((count+columns-1)/columns) * 18);
        for (unsigned i = 0; i < count; i++) {
            unsigned width = r.byte();
            check(width >= 1 && width <= 16);
            widths.push_back(uint8_t(width));
            auto pos = i/columns * 18 * stride + i%columns * 20;
            for (unsigned y = 0; y < 16; ++y)
                for (unsigned x = 0; x < 16; ++x) pixels[pos+y*stride+x] = r.byte();
        }
        for (auto& row : rows) {
            const auto n = r.half();
            check(n && n <= 320);
            for (unsigned j = 0; j < n; ++j) {
                auto g = r.half();
                check(g == line_break || g < count);
                row.glyphs.push_back(g);
            }
            check(row.glyphs.front() != 0 && row.glyphs.back() != 0);
        }
        check(r.in.peek() == EOF);
    }

    // All glyph textures stay resident between display-list submission and
    // execution. Per-message tables may change because only the CPU reads them.
    bool install(Guest g) {
        if (ready || blocked) return ready;
        auto* first = g.ram + (atlas & mask);
        if (std::any_of(first, first+0x100000, [](uint8_t b){ return b != 0; })) {
            blocked = true;
            std::fputs("Text area already in use. Using English.\n", stderr);
            return false;
        }
        unsigned height = unsigned(pixels.size()/stride);
        g.word(atlas, stride << 16 | stride);
        g.word(atlas+4, height << 16 | 0x3100);  // IA8
        for (unsigned i = 0; i < pixels.size(); ++i) g.byte(atlas+8+i, pixels[i]);
        ready = true;
        return true;
    }

    // Observe successful lookups without substituting resource pointers.
    // The bank-relative offset disambiguates repeated English dialogue.
    void remember(Guest g, uint32_t bank, uint32_t ptr) {
        uint32_t distance = ptr - bank;
        if (!ptr || distance >= 0x70d0) return;
        auto source = g.text(ptr);
        for (size_t i = 0; i < rows.size(); ++i)
            if (rows[i].offset == distance && rows[i].english == source) {
                looked_up[ptr] = i;
                return;
            }
    }

    Line translate(Guest g, uint32_t ptr) const {
        auto source = g.text(ptr);
        if (source.empty()) return {};
        auto it = looked_up.find(ptr);
        if (it != looked_up.end() && rows[it->second].english == source)
            return rows[it->second].glyphs;
        auto direct = by_text.find(source);
        if (direct != by_text.end()) return rows[direct->second].glyphs;

        // The clue summary is assembled from several banks at runtime.
        Line result;
        for (size_t pos = 0; pos < source.size();) {
            auto end = source.find('\r', pos);
            auto found = by_text.find(source.substr(pos, end-pos));
            if (found == by_text.end()) return {};
            const auto& part = rows[found->second].glyphs;
            if (!result.empty()) result.push_back(line_break);
            result.insert(result.end(), part.begin(), part.end());
            if (end == std::string::npos) break;
            pos = end + 1;
        }
        return result;
    }

    bool encode(Guest g, uint32_t slot, uint32_t source, uint32_t limit) {
        auto line = translate(g, source);
        if (line.empty() || line.size() > 768 || limit < 16 || limit > 1024) return false;
        unsigned lines = 1, advance = 0, after_space = 0;
        bool space = false;
        std::array<uint8_t, 2048> codes{};
        codes[0] = 32;
        unsigned next = 33;
        for (auto id : line) {
            if (id == line_break) {
                ++lines;
                space = false;
                advance = after_space = 0;
                continue;
            }
            if (!codes[id]) {
                if (next > 255) return false;
                codes[id] = uint8_t(next++);
            }
            if (advance + widths[id] > limit) {
                ++lines;
                advance = (id && space) ? after_space : 0;
                space = false;
            }
            if (id) {
                advance += widths[id];
                after_space += widths[id];
            } else {
                if (advance) advance += widths[0];
                after_space = 0;
                space = true;
            }
        }
        // Bound the original game's array of line starts and lengths.
        if (lines > 16 || !install(g)) return false;
        g.word(slot, 0x20000000u | ((next-1) << 16));
        g.word(slot+4, 13);
        g.word(slot+8, 1);
        g.word(slot+12, 17);
        g.word(slot+16, atlas);
        g.word(slot+20, slot+metrics);
        for (unsigned i = 0; i < widths.size(); ++i) if (codes[i]) {
            auto entry = slot + metrics + 20*(codes[i]-32);
            g.word(entry, 13);
            g.word(entry+4, 3);
            g.word(entry+8, widths[i]);
            g.word(entry+12, i%columns*20);
            g.word(entry+16, i/columns*18);
        }
        unsigned dst = slot+encoded;
        for (auto id : line) g.byte(dst++, id == line_break ? 13 : codes[id]);
        g.byte(dst, 0);
        return true;
    }

    static gpr reg(uint32_t value) { return gpr(int32_t(value)); }

    void prepare(Guest g, uint32_t address, recomp_context& c) {
        const uint32_t text = uint32_t(c.r5);
        if (address == 0x8003be30) {
            // Dialogue keeps the message pointer for the duration of the box.
            uint32_t ptr = 0x800bb4f0-shift;
            uint32_t width = g.word(0x800b2ff8-shift) - 2*g.word(0x800bb01c-shift);
            if (encode(g, dialogue, g.word(ptr), width)) g.word(ptr, dialogue+encoded);
        } else if (address == 0x8003e620 || address == 0x8003ebbc) {
            // Word wrapping and drawing use offsets into the same byte string.
            if (ready && text >= dialogue+encoded && text < dialogue+encoded+768)
                c.r4 = reg(dialogue);
        } else if (address == 0x8003e76c || address == 0x8003eaf8) {
            // Measurement and display of inventory names and centered messages.
            uint32_t width = uint32_t(c.r6);
            if (address == 0x8003eaf8) {
                uint32_t stack = uint32_t(c.r29) & mask;
                if (stack > 0x800000-24) return;
                width = g.word(stack+20);
            }
            if (encode(g, label, text, width)) {
                c.r4 = reg(label);
                c.r5 = reg(label+encoded);
            }
        }
    }
};

std::unique_ptr<Language> language;
} // namespace

void load_language(const std::filesystem::path& app, const std::filesystem::path& profile,
                   std::span<const uint8_t> rom, std::span<uint8_t> ram) {
    language.reset();
    std::ifstream file(profile/"language.txt");
    std::string code;
    file.width(16);
    if (!(file >> code) || code == "en") return;
    constexpr std::string_view supported[] = {"zh-Hans", "ru", "es", "pt-BR", "de", "ja", "fr", "pl", "ko"};
    if (std::find(std::begin(supported), std::end(supported), code) == std::end(supported)) return;
    try {
        auto candidate = std::make_unique<Language>();
        check(ram.size() == 0x800000);
        candidate->index(rom);
        candidate->read(app/"languages"/(code+".c64lang"));
        // Report base-console RAM to the game. Keep the texture and two CPU
        // font tables in the final MiB of expansion RAM for translated text.
        Guest{ram.data()}.word(0x318, 0x400000);
        language = std::move(candidate);
        std::fprintf(stderr, "Text language: %s\n", code.c_str());
    } catch (const std::exception&) {
        std::fputs("Could not read text pack. Using English.\n", stderr);
    }
}

void text_call(uint32_t address, uint8_t* ram, recomp_context* ctx, recomp_func_t* original) {
    if (!language) return original(ram, ctx);
    const uint32_t bank = uint32_t(ctx->r4);
    language->prepare({ram}, address, *ctx);
    original(ram, ctx);
    if (address == 0x80042608) language->remember({ram}, bank, uint32_t(ctx->r2));
}
} // namespace caper
