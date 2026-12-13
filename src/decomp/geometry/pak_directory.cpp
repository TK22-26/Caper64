#include "pak.h"

namespace recovered {
using namespace pak;
namespace {

void lookup_option(Memory mem, recomp_context& cpu, int filter) {
    const auto entries = mem.u32(options);
    const auto count = mem.u32(option_count);
    SavedFrame frame{mem, cpu, 24, 16, 0};
    Calls{mem,cpu}.call(0x8004D5D8, cpu.r4, entries, count, filter);
}

void selection(Memory mem, recomp_context& cpu, bool clear) {
    const auto count = mem.u32(option_count);
    cpu.r2 = 0;
    if (!count) return;
    auto entry = mem.u32(options);
    for (unsigned i = 0; i < count; ++i) {
        cpu.r3 = extend(entry);
        if (mem.u32(entry + 8)) {
            cpu.r2 = extend(mem.u32(entry + 16));
            if (!clear) return;
            mem.put32(entry + 8, 0);
        }
        entry += option_stride;
        cpu.r3 = extend(entry);
    }
}

void read_directory(Menu menu) {
    auto [mem, cpu] = static_cast<const Calls&>(menu);
    const auto stack = menu.stack;
    const auto name = stack + 88, ext = stack + 112;
    uint32_t output = filenames;
    for (unsigned slot = 0; slot < 16; ++slot) {
        const auto note = directory + slot * 32;
        menu.call(revision(0x80079BE0,0x80079C40), handle, slot, note);
        const auto status = stack + 24 + 4*slot;
        cpu.r3 = extend(status);
        mem.put32(status, cpu.r2);
        if (cpu.r2) continue;
        menu.call(0x8004D494, note + 14, name, 16, 1);
        mem.put8(name + 16, 0);
        menu.call(0x8004D494, note + 10, ext, 1, 1);
        mem.put8(ext + 1, 0);
        menu.call(revision(0x8007FA30,0x8007FA90), output, name);
        constexpr auto append = revision(0x8007F870,0x8007F8D0);
        if (mem.u8(ext)) {
            menu.call(append, output, global(0x800936EC));
            menu.call(append, output, ext);
        } else {
            menu.call(append, output, global(0x800936F0));
        }
        output += 30;
    }
    menu.call(pfs_free_bytes, handle, free_pages);
    mem.put32(free_pages, mem.s32(free_pages) >> 8);
}

void populate_directory(Menu menu) {
    auto [mem, cpu] = static_cast<const Calls&>(menu);
    auto row = [&](unsigned index) -> uint32_t {
        menu.call(0x8004D5D8, index + 4, global(0x800879C4), mem.u32(global(0x80088150)), 1);
        return cpu.r2;
    };
    unsigned visible = 0;
    bool highlight = true;
    for (unsigned slot = 0; slot < 16; ++slot) {
        if (auto item = row(slot)) mem.put32(item, 0);
        if (mem.u32(menu.stack + 24 + slot*4)) continue;
        const auto item = row(visible);
        if (item) {
            mem.put32(item, 1);
            mem.put32(item + 4, 1);
            if (highlight) {
                mem.put32(item + 8, 1);
                highlight = false;
            }
            mem.put32(item + 64, slot);
            mem.put32(menu.stack + 16, mem.u32(directory + slot * 32) >> 8);
            menu.call(format_text, global(0x80095298) + 44 * visible, global(0x800936F8),
                      visible + 1, filenames + 30 * visible);
        }
        ++visible;
    }
    menu.call(format_text, global(0x800876E4), global(0x80093710), mem.u32(free_pages));
}

} // namespace

void load_pak_font(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 0};
    Calls{mem, *ctx}.call(revision(0x8005FBC8,0x8005FC18), mem.u32(global(0x800C0D88)), global(0x800936E0));
    mem.put32(font, ctx->r2);
}

void decode_pak_name(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t input_bytes = ctx->r4, output = ctx->r5, capacity = ctx->r6;
    unsigned written = 0;
    bool masked = false;
    if (mem.u8(input_bytes) >= 66) {
        masked = ctx->r7 != 0;
        if (masked)
            for (; written < capacity; ++written) mem.put8(output + written, '*');
    } else {
        constexpr auto table = global(0x80086EE4);
        for (; written < capacity; ++written) {
            const auto src = input_bytes + written;
            if (!mem.u8(src)) {
                mem.put8(output + written, ' ');
                continue;
            }
            // The table holds (display byte, Controller Pak byte) pairs.
            for (uint32_t pair = table;; pair += 2) {
                mem.put8(output + written, mem.u8(pair));
                if (!mem.u8(pair)) break;
                ctx->r3 = mem.u8(src);
                if (ctx->r3 == mem.u8(pair + 1)) break;
            }
            if (!mem.u8(src)) break;
        }
    }
    for (auto i = written; i < capacity; ++i) mem.put8(output + i, ' ');
    ctx->r2 = masked ? 0 : written;
}

void find_pak_panel(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    ctx->r2 = 0;
    if (int32_t(ctx->r4) <= 0) return;
    const auto count = mem.u32(panel_count);
    ctx->r3 = extend(count);
    if (!count) return;
    auto panel = mem.u32(panels);
    for (unsigned i = 0; i < count; ++i) {
        ctx->r3 = extend(panel);
        if (mem.u32(panel) == uint32_t(ctx->r4)) {
            ctx->r2 = ctx->r3;
            return;
        }
        panel += panel_stride;
        ctx->r3 = extend(panel);
    }
}

void find_pak_option(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t id = ctx->r4, base = ctx->r5, count = ctx->r6;
    const int32_t visibility = ctx->r7;
    ctx->r2 = 0;
    ctx->r3 = count != 0;
    if (int32_t(id) <= 0 || !count) return;
    for (unsigned i = 0; i < count; ++i) {
        const uint32_t entry = base + option_stride * i;
        ctx->r3 = i;
        if (mem.u32(entry + 16) != id) continue;
        if (visibility == 0 && !mem.u32(entry)) continue;
        if (visibility == -1 && mem.u32(entry)) continue;
        ctx->r2 = extend(entry);
        return;
    }
    ctx->r3 = extend(count);
}

void visible_pak_option(uint8_t* ram, recomp_context* ctx) {
    lookup_option({ram, __func__}, *ctx, 0);
}

void hidden_pak_option(uint8_t* ram, recomp_context* ctx) {
    lookup_option({ram, __func__}, *ctx, -1);
}

void selected_pak_option(uint8_t* ram, recomp_context* ctx) {
    selection({ram, __func__}, *ctx, false);
}

void clear_pak_selection(uint8_t* ram, recomp_context* ctx) {
    selection({ram, __func__}, *ctx, true);
}

void pak_option_value(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 1};
    invoke(0x8004D670, ram, ctx);
    ctx->r3 = ctx->r2;
    ctx->r2 = ctx->r3 && mem.s32(ctx->r3 + 44) > 0 ? extend(mem.u32(ctx->r3 + 64)) : 0;
}

void initialize_pak_status(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 2};
    Menu menu{{mem,*ctx}, frame.base};
    menu.call(acquire);
    auto result = menu.init();
    if (result == 2) result = menu.init();
    menu.finish_probe(result);
}

void poll_pak_status(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 24, 2};
    Menu menu{{mem,*ctx}, frame.base};
    menu.call(acquire);
    menu.call(pfs_free_bytes, handle, frame.base + 16);
    const auto result = ctx->r2 == 5 ? menu.init() : uint32_t(ctx->r2);
    menu.finish_probe(result);
}

void refresh_pak_directory(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 160, 120, 9};
    Menu menu{{mem,*ctx}, frame.base};
    menu.call(connected, 0, 1);
    if (ctx->r2) {
        menu.call(0x8004D71C);
        menu.call(acquire);
        const auto status = menu.init();
        menu.call(release);
        if (status) {
            ctx->r2 = extend(cancel);
            return;
        }
        menu.call(acquire);
        read_directory(menu);
        menu.call(release);
        menu.call(connected, 0, 1);
        if (ctx->r2) {
            populate_directory(menu);
            ctx->r2 = 0;
            return;
        }
    }
    ctx->r2 = extend(mem.u32(status_code));
}

} // namespace recovered
