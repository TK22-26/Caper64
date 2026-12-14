#include "language.hpp"
#include "menu_text.hpp"
#include "scooby/languages.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace caper {
namespace {
using scooby::frontend::TextPack;
using scooby::frontend::language_codes;
using Line = TextPack::Line;
constexpr uint16_t line_break = TextPack::line_break;
// Native heaps and framebuffers end below 4 MiB. Only the CPU reads the
// three font tables. The display lists refer to an atlas until execution.
// Two lists can be queued, so keep three atlas slots for rapid changes.
constexpr uint32_t atlases[] = {0x80700000, 0x80600000, 0x80500000};
constexpr uint32_t single = 0x807d0000, dialogue = 0x807e0000, label = 0x807f0000;
constexpr uint32_t metrics = 32, encoded = 0x1400;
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
static_assert(8 + TextPack::stride * ((TextPack::max_glyphs+TextPack::columns-1)/TextPack::columns) * 18
              < single - atlases[0]);
constexpr unsigned credit_headings[] = {
    5, 6, 10, 15, 20, 24, 28, 32, 33, 37, 41, 46, 50, 56, 60, 70, 77, 83,
    92, 96, 100, 104, 108, 114, 120, 124, 128, 132, 136, 144, 155, 158, 161, 164, 167, 173,
    187, 190, 193, 196, 215, 218, 222, 234, 238, 239, 241, 244, 246, 249, 252, 256, 259, 262
};
static_assert(std::size(credit_headings) == TextPack::heading_count);
static_assert(std::size(system_offsets) == TextPack::prompt_count);

void check(bool ok) {
    if (!ok) throw std::runtime_error("Invalid text pack or cartridge index");
}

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

struct Cartridge {
    struct Row { uint32_t offset; std::string english; };
    std::vector<Row> rows;
    std::multimap<uint32_t, size_t> by_offset;
    std::map<std::string, size_t> by_text;
    std::map<uint32_t, size_t> looked_up;
    std::string original_credits;
    struct Surface { std::string name; uint32_t size, compressed_size; };
    std::map<uint32_t, Surface> textures;
    uint32_t shift = 0;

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
                by_offset.emplace(offset, rows.size());
                rows.push_back({offset, std::move(english)});
            }
        }
        check(rows.size() == TextPack::message_count);
        index_menus(cart);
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
            const auto relative = be(rec);
            if (relative >= cart.size()-(0xa8de40-shift)-16) continue;
            const auto name = 0xa8de40-shift+relative;
            if (cart[name+11] != 0) continue;
            std::string key(reinterpret_cast<const char*>(cart.data()+name),11);
            if (!key.starts_with("NAU90930") && !key.starts_with("NAU90927") &&
                !key.starts_with("NAU90919") && !key.starts_with("NEU90834") &&
                !key.starts_with("NEU90848") && !MenuText::scene(key)) continue;
            auto offset = be(rec+4);
            check(offset <= cart.size()-(0xd0d3f0-shift)-12);
            auto payload = 0xd0d3f0-shift+offset;
            check(be(payload+4) == 0x59617930 && be(payload) == be(payload+8));
            textures.emplace(offset, Surface{key,be(payload),be(rec+8)});
        }
    }

    // Observe lookups even in English. A later switch needs the precise
    // translated variant when two keys share the same English text.
    void remember(Guest g, uint32_t bank, uint32_t ptr) {
        if (!ptr || ptr < bank) return;
        auto [it, end] = by_offset.equal_range(ptr-bank);
        for (; it != end; ++it) {
            if (rows[it->second].english == g.text(ptr)) {
                looked_up[ptr] = it->second;
                return;
            }
        }
    }
};

// The game's line table holds up to 16 (byte offset, byte count) pairs.
// Match measure_line_break in the game. A forced break
// consumes its CR, while a break at a space leaves it for the next row.
struct Lines {
    struct Row { uint32_t offset, length; };
    std::array<Row,16> rows{};
    uint32_t count = 0;

    bool wrap(const Line& text, const std::vector<uint8_t>& widths, uint32_t limit) {
        size_t cursor = 0;
        while (cursor < text.size()) {
            if (count == rows.size()) return false;
            while (cursor < text.size() && !text[cursor]) ++cursor;
            size_t start = cursor, space = cursor;
            unsigned width = 0;
            while (cursor < text.size()) {
                const auto id = text[cursor];
                if (id == line_break) { ++cursor; break; }
                width += widths[id];
                if (width > limit) {
                    if (id && space != start) cursor = space;
                    break;
                }
                if (!id) space = cursor;
                ++cursor;
            }
            if (cursor == start) return false;
            rows[count++] = {uint32_t(start),uint32_t(cursor-start)};
        }
        return count != 0;
    }
};

struct Language : TextPack {
    const Cartridge& index;
    std::map<std::string, Line> prompts;
    std::string pages, free_pages;
    Line credits;
    uint32_t atlas = 0;

    Language(const std::filesystem::path& path, const Cartridge& source, std::span<const uint8_t> cart)
        : TextPack(path), index(source) {
        if (system.empty()) return; // C6L1 has only dialogue and item names.
        // Unchanged words use the pack's typeface and the player's text.
        // Empty image labels are left alone by MenuText::label.
        auto inherit = [this](Line& line, std::string_view text) {
            if (!line.empty()) return;
            check(!text.empty() && text.size() <= 320);
            for (unsigned char c : text) {
                check(c == '\r' || (c >= 32 && c <= 126));
                line.push_back(c == '\r' ? line_break : ascii[c-32]);
            }
        };
        for (size_t i = 0; i < messages.size(); ++i)
            inherit(messages[i], index.rows[i].english);
        for (size_t i = 0; i < system.size(); ++i) {
            const auto offset = system_offsets[i];
            auto p = reinterpret_cast<const char*>(cart.data() + offset - index.shift);
            auto end = static_cast<const char*>(std::memchr(p, 0, 96));
            check(end && end > p);
            std::string key(p, end);
            if (offset == 0x5bf08) pages = key;
            if (offset == 0x5bf10) {
                check(key.ends_with(" %d"));
                key.resize(key.size()-3);
                free_pages = key;
            }
            inherit(system[i], key);
            check(prompts.emplace(key, std::move(system[i])).second);
        }
        // Keep the original credits' names and all scrolling line breaks.
        const auto& text = index.original_credits;
        size_t heading = 0, pos = 0;
        for (unsigned row = 1; pos < text.size(); ++row) {
            size_t end = text.find('\r',pos);
            if (end == std::string::npos) end = text.size();
            if (heading < headings.size() && credit_headings[heading] == row) {
                auto& translated = headings[heading++];
                inherit(translated, std::string_view(text).substr(pos,end-pos));
                credits.insert(credits.end(),translated.begin(),translated.end());
            } else {
                for (size_t i = pos; i < end; ++i) {
                    auto ch = static_cast<unsigned char>(text[i]);
                    check(ch >= 32 && ch <= 126);
                    credits.push_back(ascii[ch-32]);
                }
            }
            if (end < text.size()) credits.push_back(line_break);
            pos = end+1;
        }
        check(heading == headings.size() && credits.size() <= credit_capacity);
    }

    void install(Guest g, uint32_t slot) {
        atlas = slot;
        unsigned height = unsigned(pixels.size()/stride);
        g.word(atlas, stride << 16 | stride);
        g.word(atlas+4, height << 16 | 0x3100);  // IA8
        for (unsigned i = 0; i < pixels.size(); ++i) g.byte(atlas+8+i, pixels[i]);
    }

    Line translate(Guest g, uint32_t ptr) const {
        auto source = g.text(ptr);
        if (source.empty()) return {};
        auto it = index.looked_up.find(ptr);
        if (it != index.looked_up.end() && index.rows[it->second].english == source)
            return messages[it->second];
        auto direct = index.by_text.find(source);
        if (direct != index.by_text.end()) return messages[direct->second];

        // The clue summary is assembled from several banks at runtime.
        Line result;
        for (size_t pos = 0; pos < source.size();) {
            auto end = source.find('\r', pos);
            auto found = index.by_text.find(source.substr(pos, end-pos));
            if (found == index.by_text.end()) return {};
            const auto& part = messages[found->second];
            if (!result.empty()) result.push_back(line_break);
            result.insert(result.end(), part.begin(), part.end());
            if (end == std::string::npos) break;
            pos = end + 1;
        }
        return result;
    }

    bool encode(Guest g, uint32_t slot, uint32_t source, uint32_t limit, Lines* wrapped = nullptr) const {
        auto text = g.text(source,4096);
        if (slot == label && !credits.empty() && text == index.original_credits)
            return encode_line(g, slot, credits, limit, nullptr, true);
        auto it = prompts.find(text);
        return encode_line(g, slot, it == prompts.end() ? translate(g, source) : it->second, limit, wrapped);
    }

    bool encode_line(Guest g, uint32_t slot, const Line& line, uint32_t limit,
                     Lines* wrapped = nullptr, bool scrolling = false) const {
        if (line.empty() || line.size() > (scrolling ? credit_capacity : 768u) || limit < 16 || limit > 1024) return false;
        Lines layout;
        if (!scrolling && !layout.wrap(line,widths,limit)) return false;
        std::array<uint8_t, max_glyphs> codes{};
        codes[0] = 32;
        unsigned next = 33;
        for (auto id : line) {
            if (id == line_break || codes[id]) continue;
            if (next > 255) return false;
            codes[id] = uint8_t(next++);
        }
        if (wrapped) *wrapped = layout;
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

    void single_line(Guest g, CpuContext& c, bool draw, GuestRoutine* original) {
        // Menu and Pak code measures a null-terminated string, but the draw
        // call gets an explicit byte count. Replace both consistently. Leave
        // partial draws and already translated dialogue fragments untouched.
        uint32_t ptr = uint32_t(draw ? c.r7 : c.r5);
        if (prompts.empty() || !ptr || (ptr & mask) >= (atlases[2] & mask))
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

    void prepare(Guest g, uint32_t address, CpuContext& c) {
        const uint32_t text = uint32_t(c.r5);
        if (address == 0x8003e620 || address == 0x8003ebbc) {
            // Word wrapping and drawing use offsets into the same byte string.
            if (text >= dialogue+encoded && text < dialogue+encoded+768)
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

// Keep the original game layout as well as the original pointer. Reopening
// the dialogue or replaying its script would reset its page and countdown.
// The game recalculates the background from these rows on every draw.
struct Conversation {
    // Data addresses use the USA 1.1 layout, shifted down by 96 for 1.0.
    static constexpr uint32_t message = 0x800bb4f0, line_table = 0x800bb4f8, line_count = 0x800c0268;
    static constexpr uint32_t box_width = 0x800b2ff8, padding = 0x800bb01c, first_line = 0x800c0e14;
    static constexpr uint32_t rows_per_page = 0x800bb9d4, screen_mode = 0x800bb014;
    uint32_t source = 0, current = 0;
    Lines english;

    void capture(Guest g, uint32_t shift) {
        source = current = g.word(message-shift);
        english.count = g.word(line_count-shift);
        if (!source || english.count > english.rows.size()) {
            english.count = 0;
            return;
        }
        for (unsigned i = 0; i < english.count; ++i) {
            const auto row = line_table-shift+8*i;
            english.rows[i] = {g.word(row),g.word(row+4)};
        }
    }

    void change(Guest g, uint32_t shift, const Language* language) {
        if (!english.count || g.word(message-shift) != current) return;
        const auto width = g.word(box_width-shift) - 2*g.word(padding-shift);
        Lines translated;
        const bool ok = language && language->encode(g,dialogue,source,width,&translated);
        const auto& layout = ok ? translated : english;
        current = ok ? dialogue+encoded : source;
        g.word(message-shift,current);
        g.word(line_count-shift,layout.count);
        for (unsigned i = 0; i < layout.count; ++i) {
            const auto row = line_table-shift+8*i;
            g.word(row,layout.rows[i].offset);
            g.word(row+4,layout.rows[i].length);
        }
        // Stay on the same page, or the last available page if shorter.
        const auto first = first_line-shift;
        const auto capacity = g.word(rows_per_page-shift);
        if (capacity && g.word(first) >= layout.count)
            g.word(first,((layout.count-1)/capacity)*capacity);
    }
};

// A cache hit will never run the decompressor again. Retain the unmodified
// texels in host memory for as long as their guest record is still live.
struct MenuImage {
    uint32_t record, address;
    std::vector<uint8_t> english, drawn;

    bool valid(Guest g, uint32_t offset, const Cartridge::Surface& asset) const {
        const uint32_t dst = address & mask;
        return dst && !(dst%8) && dst < 0x400000 && asset.size <= 0x400000-dst &&
               g.word(record+4) == offset && g.word(record+8) == asset.compressed_size &&
               g.word(record+12) == address && g.text(g.word(record),16) == asset.name;
    }

    bool update(Guest g, uint32_t offset, const Cartridge::Surface& asset, const Language* language) {
        if (!valid(g,offset,asset)) return false;
        auto* bytes = g.ram+(address & mask);
        if (english.empty()) {
            english.assign(bytes,bytes+asset.size);
        } else {
            // Never overwrite a released buffer or one altered by the game.
            const auto& previous = drawn.empty() ? english : drawn;
            if (!std::equal(previous.begin(),previous.end(),bytes)) return false;
        }
        if (language) {
            drawn = english;
            MenuText(drawn,language->menu,language->widths,language->pixels,TextPack::columns)
                .render(asset.name);
            std::copy(drawn.begin(),drawn.end(),bytes);
        } else if (!drawn.empty()) {
            std::copy(english.begin(),english.end(),bytes);
            drawn.clear();
        }
        return true;
    }
};

struct Session {
    Cartridge cart;
    std::array<std::unique_ptr<Language>,language_codes.size()> packs;
    std::map<uint32_t,MenuImage> surfaces;
    Conversation box;
    uint32_t available = 1, boot_size = 0;
    unsigned next_atlas = 0;
    Language *active = nullptr, *pending = nullptr;

    void observe(Guest g, uint32_t record, uint32_t result) {
        if (!result) return;
        auto offset = g.word(record+4);
        auto it = cart.textures.find(offset);
        if (it == cart.textures.end()) return;
        MenuImage image{record,result,{},{}};
        if (image.update(g,offset,it->second,active)) surfaces[offset] = std::move(image);
    }

    void begin_frame(Guest g) {
        if (active == pending) return;
        active = pending;
        // The heap and framebuffer layout is fixed. Mirror the base-console
        // memory report used by translated boots while a font is selected.
        g.word(0x318,active ? 0x400000 : boot_size);
        if (active) {
            active->install(g,atlases[next_atlas]);
            next_atlas = (next_atlas+1)%std::size(atlases);
        }
        if (g.word(Conversation::screen_mode-cart.shift) == 3)
            box.change(g,cart.shift,active);
        for (auto it = surfaces.begin(); it != surfaces.end();) {
            if (it->second.update(g,it->first,cart.textures.at(it->first),active)) ++it;
            else it = surfaces.erase(it);
        }
    }
};

std::unique_ptr<Session> session;
} // namespace

void load_language(const std::filesystem::path& app, uint32_t selected,
                   std::span<const uint8_t> rom, std::span<uint8_t> ram) {
    session.reset();
    // Read once before starting the guest clock. Browsing languages while
    // paused never performs I/O and cannot lose an active pack on disk.
    auto next = std::make_unique<Session>();
    bool indexed = false;
    for (unsigned i = 1; i < language_codes.size(); ++i) {
        const auto code = language_codes[i];
        const auto path = app/"languages"/(std::string(code)+".c64lang");
        std::error_code error;
        if (!std::filesystem::is_regular_file(path,error)) continue;
        if (!indexed) {
            if (ram.size() != 0x800000 ||
                std::any_of(ram.begin()+(atlases[2]&mask),ram.end(),[](uint8_t b){ return b != 0; })) {
                std::fputs("Text area unavailable. Using English.\n",stderr);
                return;
            }
            try {
                next->cart.index(rom);
            } catch (const std::exception&) {
                std::fputs("Could not read cartridge text index. Using English.\n",stderr);
                return;
            }
            indexed = true;
        }
        try {
            next->packs[i] = std::make_unique<Language>(path,next->cart,rom);
            next->available |= 1u<<i;
        } catch (const std::exception&) {
            std::fprintf(stderr,"Could not read %s text pack.\n",code);
        }
    }
    if (next->available == 1) return;
    const Guest g{ram.data()};
    next->boot_size = g.word(0x318);
    session = std::move(next);
    select_language(selected);
    session->begin_frame(g);
}

uint32_t language_mask() {
    return session ? session->available : 1;
}

void select_language(uint32_t selected) {
    if (!session) return;
    session->pending = selected < session->packs.size() ? session->packs[selected].get() : nullptr;
}

void text_call(uint32_t address, uint8_t* ram, CpuContext* ctx, GuestRoutine* original) {
    if (!session) return original(ram,ctx);
    const Guest g{ram};
    if (address == 0x80060d9c) {
        session->begin_frame(g);
    } else if (address == 0x8005fb2c) {
        const uint32_t record = uint32_t(ctx->r5) & mask;
        const bool fresh = record && record <= 0x800000-16 && !g.word(record+12);
        original(ram,ctx);
        if (fresh) session->observe(g,record,uint32_t(ctx->r2));
        return;
    } else if (address == 0x80042608) {
        const uint32_t bank = uint32_t(ctx->r4);
        original(ram,ctx);
        session->cart.remember(g,bank,uint32_t(ctx->r2));
        return;
    } else if (address == 0x8003be30) {
        // Let the game build its English rows once, even on a translated
        // boot. Switching back will not need a second texture lookup.
        original(ram,ctx);
        session->box.capture(g,session->cart.shift);
        if (session->active) session->box.change(g,session->cart.shift,session->active);
        return;
    } else if (auto* language = session->active) {
        if (address == 0x80067818 || address == 0x80067f20)
            return language->single_line(g,*ctx,address == 0x80067f20,original);
        language->prepare(g,address,*ctx);
    }
    original(ram,ctx);
}
} // namespace caper
