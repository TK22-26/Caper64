#include "language.hpp"
#include "menu_text.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace caper {
namespace {
using Line = std::vector<uint16_t>;
constexpr uint16_t line_break = 0xffff;
constexpr size_t entry_count = 461;
constexpr uint32_t atlas = 0x80700000, single = 0x807d0000, dialogue = 0x807e0000, label = 0x807f0000;
constexpr uint32_t metrics = 32, encoded = 0x1400;
constexpr unsigned columns = 48, stride = columns * 20;
constexpr uint32_t mask = 0x1fffffff;
// Resident strings in cartridge order, with two fragments from the Pak
// page counters at the end. Duplicate captions share the same translation.
constexpr uint32_t system_offsets[] = {
    0x4f74c, 0x4f77c, 0x4f7ac, 0x4f7dc, 0x4f80c, 0x4f828, 0x4f83c, 0x4f84c,
    0x4f874, 0x4f890, 0x4f8b0, 0x4f8cc, 0x4f8f4, 0x4f910, 0x4f930, 0x4f944,
    0x4f95c, 0x4f978, 0x4f9cc, 0x4f9d4, 0x4f9f4, 0x4fa0c, 0x4fa18, 0x4fa3c,
    0x4fa54, 0x4fa8c, 0x4fab0, 0x4facc, 0x4fad0, 0x4fad4, 0x4faf8, 0x4fed0,
    0x4fef8, 0x4ff0c, 0x50d08, 0x5b50c, 0x5b8a8, 0x5b8b4, 0x5bd34, 0x5bf20,
    0x5bf38, 0x5bf64, 0x5bf84, 0x5c4e8, 0x5bf08, 0x5bf10
};
static_assert(8 + stride * ((2048+columns-1)/columns) * 18 < single - atlas);
constexpr unsigned credit_headings[] = {
    5, 6, 10, 15, 20, 24, 28, 32, 33, 37, 41, 46, 50, 56, 60, 70, 77, 83,
    92, 96, 100, 104, 108, 114, 120, 124, 128, 132, 136, 144, 155, 158, 161, 164, 167, 173,
    187, 190, 193, 196, 215, 218, 222, 234, 238, 239, 241, 244, 246, 249, 252, 256, 259, 262
};
constexpr unsigned menu_count = 33, scene_count = 21;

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
    std::string text(uint32_t p, size_t max_size = 1024) const {
        std::string s;
        p &= mask;
        while (p < 0x800000 && s.size() < max_size) {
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
    std::map<std::string, Line> prompts;
    std::string pages, free_pages;
    std::array<uint16_t, 95> ascii{};
    std::vector<Line> menu;
    std::string original_credits;
    Line credits;
    struct Surface { std::string name; uint32_t size, compressed_size; };
    std::map<uint32_t, Surface> textures;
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
                if (key == "CREDITS") original_credits = string_at(be(entries+8*j+4));
                else if (key != "DUMMY")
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

    void index_menus(std::span<const uint8_t> cart) {
        auto be = [cart](uint32_t p) {
            check(p <= cart.size()-4);
            return (uint32_t(cart[p])<<24) | (uint32_t(cart[p+1])<<16) |
                   (uint32_t(cart[p+2])<<8) | cart[p+3];
        };
        // Only target named resources in the verified texture bank. The
        // lookup record carries a relative offset which is stable on reload.
        for (uint32_t rec = 0xcfc1bc-shift; rec < 0xd02c8c-shift; rec+=16) {
            uint32_t name = 0xa8de40-shift+be(rec);
            if (name >= cart.size()-16 || cart[name+11] != 0) continue;
            std::string key(reinterpret_cast<const char*>(cart.data()+name),11);
            if (!key.starts_with("NAU90930") && !key.starts_with("NAU90927") &&
                !key.starts_with("NAU90919") && !key.starts_with("NEU90834") &&
                !key.starts_with("NEU90848") && !MenuText::scene(key)) continue;
            auto offset = be(rec+4);
            auto payload = 0xd0d3f0-shift+offset;
            check(be(payload+4) == 0x59617930 && be(payload) == be(payload+8));
            textures.emplace(offset, Surface{key,be(payload),be(rec+8)});
        }
    }

    void render_menu(Guest g, uint32_t record, uint32_t result) const {
        if (!result || textures.empty()) return;
        auto match = textures.find(g.word(record+4));
        if (match == textures.end()) return;
        const auto& t = match->second;
        auto dst = result & mask;
        if (dst%8 || dst >= (atlas & mask) || t.size > (atlas & mask)-dst ||
            g.word(record+8) != t.compressed_size || g.word(record+12) != result ||
            g.text(g.word(record),16) != t.name) return;
        MenuText({g.ram+dst,t.size},menu,widths,pixels,columns).render(t.name);
    }

    void read(const std::filesystem::path& path, std::span<const uint8_t> cart) {
        Reader r{std::ifstream(path, std::ios::binary)};
        check(r.half() == 0x3643);
        auto version = r.half();
        check(version == 0x314c || version == 0x324c);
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
        auto read_line = [&](bool wrapped) {
            Line line;
            const auto n = r.half();
            check(n && n <= 320);
            for (unsigned j = 0; j < n; ++j) {
                auto g = r.half();
                check((wrapped && g == line_break) || g < count);
                line.push_back(g);
            }
            check(line.front() != 0 && line.back() != 0);
            return line;
        };
        for (auto& row : rows) row.glyphs = read_line(true);
        if (version == 0x324c) {
            check(r.half() == std::size(system_offsets));
            for (auto offset : system_offsets) {
                auto p = reinterpret_cast<const char*>(cart.data() + offset - shift);
                auto end = static_cast<const char*>(std::memchr(p, 0, 96));
                check(end && end > p);
                std::string key(p, end);
                if (offset == 0x5bf08) pages = key;
                if (offset == 0x5bf10) {
                    check(key.ends_with(" %d"));
                    key.resize(key.size()-3);
                    free_pages = key;
                }
                check(prompts.emplace(key, read_line(false)).second);
            }
            for (auto& id : ascii) {
                id = r.half();
                check(id < count);
            }
            check(ascii[0] == 0);
            check(r.half() == menu_count + std::size(credit_headings));
            for (unsigned i = 0; i < menu_count; ++i) menu.push_back(read_line(false));
            index_menus(cart);

            // The credits are one scrolling string. Copy the names and line
            // breaks from this cartridge, replacing only the localized rows.
            size_t heading = 0, pos = 0;
            for (unsigned row = 1; pos < original_credits.size(); ++row) {
                size_t end = original_credits.find('\r',pos);
                if (end == std::string::npos) end = original_credits.size();
                if (heading < std::size(credit_headings) && credit_headings[heading] == row) {
                    auto translated = read_line(false);
                    credits.insert(credits.end(),translated.begin(),translated.end());
                    ++heading;
                } else {
                    for (size_t i = pos; i < end; ++i) {
                        auto ch = static_cast<unsigned char>(original_credits[i]);
                        check(ch >= 32 && ch <= 126);
                        credits.push_back(ascii[ch-32]);
                    }
                }
                if (end < original_credits.size()) credits.push_back(line_break);
                pos = end+1;
            }
            check(heading == std::size(credit_headings) && credits.size() <= 4096);
            check(r.half() == scene_count);
            for (unsigned i = 0; i < scene_count; ++i) menu.push_back(read_line(false));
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
        auto text = g.text(source,4096);
        if (slot == label && !credits.empty() && text == original_credits)
            return encode_line(g, slot, credits, limit, true);
        auto it = prompts.find(text);
        return encode_line(g, slot, it == prompts.end() ? translate(g, source) : it->second, limit);
    }

    bool encode_line(Guest g, uint32_t slot, const Line& line, uint32_t limit, bool scrolling = false) {
        if (line.empty() || line.size() > (scrolling ? 4096u : 768u) || limit < 16 || limit > 1024) return false;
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
        if ((!scrolling && lines > 16) || !install(g)) return false;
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

    Line caption(std::string_view source) const {
        if (source.empty() || prompts.empty()) return {};
        auto match = prompts.find(std::string(source));
        if (match != prompts.end()) return match->second;
        // Preserve slot numbers, Pak note names and counts produced by the
        // original formatter. Never pass translation data to its printf.
        Line line;
        bool suffix = source.ends_with(pages) && source.find(':') != source.npos;
        if (suffix) {
            source.remove_suffix(pages.size());
        } else if (source.starts_with(free_pages)) {
            line = prompts.at(free_pages);
            source.remove_prefix(free_pages.size());
            if (source.find_first_not_of(" 0123456789") != source.npos) return {};
        } else return {};
        for (unsigned char c : source) {
            if (c < 32 || c > 126) return {};
            line.push_back(ascii[c-32]);
        }
        if (suffix) {
            auto& tail = prompts.at(pages);
            line.insert(line.end(), tail.begin(), tail.end());
        }
        return line;
    }

    void single_line(Guest g, recomp_context& c, bool draw, recomp_func_t* original) {
        // Menu and Pak code measures a null-terminated string, but the draw
        // call gets an explicit byte count. Replace both consistently. Leave
        // partial draws and already translated dialogue fragments untouched.
        uint32_t ptr = uint32_t(draw ? c.r7 : c.r5);
        if (prompts.empty() || !ptr || (ptr & mask) >= (atlas & mask))
            return original(g.ram, &c);
        auto source = g.text(ptr);
        uint32_t stack = uint32_t(c.r29) & mask;
        if (draw && (stack > 0x800000-20 || g.word(stack+16) != source.size()))
            return original(g.ram, &c);
        auto line = caption(source);
        if (!encode_line(g, single, line, 480)) return original(g.ram, &c);
        c.r4 = reg(single);
        if (!draw) {
            c.r5 = reg(single+encoded);
            return original(g.ram, &c);
        }
        c.r7 = reg(single+encoded);
        g.word(stack+16, uint32_t(line.size()));
        original(g.ram, &c);
        g.word(stack+16, uint32_t(source.size()));
    }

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
        candidate->read(app/"languages"/(code+".c64lang"), rom);
        // Report base-console RAM to the game. Keep the texture and three CPU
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
    if (address == 0x8005fb2c) {
        // Repaint only freshly decompressed surfaces. Leave cached lookups
        // and the cartridge untouched.
        Guest g{ram};
        uint32_t record = uint32_t(ctx->r5) & mask;
        bool fresh = record && record <= 0x800000-16 && !g.word(record+12);
        original(ram, ctx);
        if (fresh) language->render_menu(g,record,uint32_t(ctx->r2));
        return;
    }
    if (address == 0x80067818 || address == 0x80067f20)
        return language->single_line({ram}, *ctx, address == 0x80067f20, original);
    const uint32_t bank = uint32_t(ctx->r4);
    language->prepare({ram}, address, *ctx);
    original(ram, ctx);
    if (address == 0x80042608) language->remember({ram}, bank, uint32_t(ctx->r2));
}
} // namespace caper
