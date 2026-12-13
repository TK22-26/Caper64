#include "pak.h"

namespace recovered {
using namespace pak;
namespace {

struct Layout {
    unsigned panel_base, option_base, count;
    uint32_t first_panel() const { return global(0x80080000 + panel_base); }
    uint32_t first_option() const { return global(0x80080000 + option_base); }
    uint32_t size_field() const { return global(0x80080000 + count); }
};

constexpr Layout pages[] = {
    {0x7720,0x79C4,0x8150}, {0x8154,0x81B8,0x82CC},
    {0x82D0,0x8394,0x8504}, {0x8510,0x85F4,0x881C},
    {0x8820,0x8964,0x8C44}, {0x8E04,0x8F88,0x93D8},
    {0x93DC,0x9560,0x99B0}, {0x8C48,0x8CEC,0x8E00},
    {0x99B4,0x99D8,0x9AEC}, {0x9AF0,0x9B14,0x9C28},
};

void reset_layout(Memory mem) {
    mem.put32(panels, 0);
    mem.put32(panel_count, 0);
    mem.put32(options, 0);
    mem.put32(option_count, 0);
}

struct Page : Calls {
    void configure(uint32_t id) const {
        cpu.r3 = extend(id - 1);
        if (id == 0 || id > 10) {
            reset_layout(mem);
            return;
        }
        if (id == 6) call(0x8004D7B0);
        const auto layout = pages[id - 1];
        const auto entries = layout.first_option();
        const auto textures = mem.u32(entries - 4);
        const auto count = mem.u32(layout.size_field());
        cpu.r3 = extend(textures);
        cpu.r4 = extend(count);
        mem.put32(panels,layout.first_panel());
        mem.put32(options,entries);
        mem.put32(panel_count,textures);
        mem.put32(option_count,count);

        if (id == 1) call(0x8004D8F4);
        if (id == 8) {
            for (unsigned slider : {76, 77}) {
                const auto n = slider == 76 ? count : mem.u32(layout.size_field());
                call(0x8004D5D8, slider, entries, n, 1);
                cpu.r3 = cpu.r2;
                if (cpu.r3)
                    mem.put32(cpu.r3 + 64, mem.u32(global(slider == 76 ? 0x80086EE0 : 0x80086EDC)));
            }
            const auto start = mem.u32(global(0x800866D8));
            call(revision(0x80068C70,0x80068CC0), start, mem.u32(global(0x800866DC)) - start);
            mem.put32(music_data,cpu.r2);
            mem.put32(music_handle,0);
        }
    }

    bool load_panels() const {
        for (unsigned offset = 0, i = 0;; offset += panel_stride) {
            const auto panel = mem.u32(panels) + offset;
            cpu.r5 = extend(panel);
            if (!mem.u32(panel + 28)) {
                call(revision(0x8005FBC8,0x8005FC18), mem.u32(assets), panel + 8);
                cpu.r3 = extend(mem.u32(panels) + offset);
                mem.put32(cpu.r3 + 24,cpu.r2);
                if (!cpu.r2) return false;
            }
            if (++i >= mem.u32(panel_count)) return true;
        }
    }

    bool validate_options(uint32_t& selected) const {
        if (!mem.u32(option_count)) return true;
        for (unsigned offset = 0, i = 0;; offset += option_stride) {
            for (unsigned field : {20, 32, 44}) {
                const auto entry = mem.u32(options) + offset;
                cpu.r4 = extend(mem.u32(entry + field));
                if (field == 20) mem.put32(entry + 88,0);
                if (int32_t(cpu.r4) <= 0) continue;
                call(0x8004D580);
                if (!cpu.r2) return false;
            }
            const auto entry = mem.u32(options) + offset;
            cpu.r3 = extend(entry);
            if (mem.u32(entry + 8)) {
                if (!selected && mem.u32(entry + 4) && mem.u32(entry))
                    selected = mem.u32(entry + 16);
                else
                    mem.put32(mem.u32(options) + offset + 8, 0);
            }
            if (++i >= mem.u32(option_count)) return true;
        }
    }

    void pick_default() const {
        const auto count = mem.u32(option_count);
        if (!count) return;
        auto option = mem.u32(options);
        for (unsigned i = 0; i < count; ++i) {
            cpu.r3 = extend(option);
            if (mem.u32(option + 4) && mem.u32(option)) {
                mem.put32(option + 8,1);
                return;
            }
            option += option_stride;
            cpu.r3 = extend(option);
        }
    }

    bool load() const {
        mem.put32(global(0x80086E9C),0);
        mem.put32(music_handle,0);
        mem.put32(music_data,0);
        call(0x8004D460);
        call(0x8003D5C4);
        configure(mem.u32(active_menu));
        if (!mem.u32(panels)) return false;
        cpu.r3 = extend(mem.u32(panel_count));
        if (!cpu.r3 || !mem.u32(options) || !mem.u32(option_count)) return false;
        uint32_t selected = 0;
        if (!load_panels() || !validate_options(selected)) {
            call(0x8004F230);
            return false;
        }
        if (!selected) pick_default();
        call(0x8004DBDC, -3);
        return true;
    }
};

struct Navigation : Calls {
    uint32_t current, previous;

    bool pressed(unsigned button) const {
        return (mem.u16(current) & button) && !(mem.u16(previous) & button);
    }
    bool tilt(unsigned axis, int sign) const {
        if (sign > 0) return mem.s8(current + axis) > 64 && mem.s8(previous + axis) < 64;
        return mem.s8(current + axis) < -64 && mem.s8(previous + axis) >= -63;
    }

    uint32_t active() const {
        call(0x8004D6C8);
        const uint32_t id = cpu.r2;
        call(0x8004D670,id);
        cpu.r3 = cpu.r2;
        return id;
    }

    int move(uint32_t id, unsigned direction) const {
        mem.put32(idle_ticks, 0);
        call(0x8004FA0C,id,direction);
        const auto next = cpu.r2;
        if (!next) return 0;
        call(0x8004D71C);
        call(0x8004D670,next);
        cpu.r3 = cpu.r2;
        if (!cpu.r3) return 0;
        mem.put32(cpu.r3 + 8,1);
        return -3;
    }

    int adjust(uint32_t option) const {
        cpu.r5 = mem.u16(current);
        bool increase = cpu.r5 & 0x100;
        if (!increase) {
            cpu.r4 = extend(mem.s8(current + 2));
            increase = int32_t(cpu.r4) > 64;
            if (!increase && !(cpu.r5 & 0x200) && int32_t(cpu.r4) >= -64) return 0;
        }
        const auto level = mem.s32(option + 64);
        if (increase) cpu.r4 = extend(level);
        mem.put32(idle_ticks,0);
        if ((increase && level >= 100) || (!increase && level <= 0)) return 0;
        mem.put32(option + 64,uint32_t(level) + (increase ? 1 : -1));
        call(0x8004D6C8);
        cpu.r3 = extend(0x80000000);
        return int32_t(uint32_t(cpu.r2) ^ 0x80000000u);
    }

    int read() const {
        if (pressed(0x1000)) {
            mem.put32(idle_ticks,0);
            const auto id = active();
            return cpu.r3 && (mem.u32(cpu.r3 + 84) & 1) ? int(id) : -1;
        }
        if (pressed(0x4000)) {
            mem.put32(idle_ticks,0);
            return -2;
        }
        if (pressed(0x8000)) {
            mem.put32(idle_ticks,0);
            const auto id = active();
            return cpu.r3 && (mem.u32(cpu.r3 + 84) & 0x81) == 1 ? 0 : int(id);
        }
        const auto id = active();
        const uint32_t selected = cpu.r3;
        if (!selected) return 0;
        if (pressed(0x800) || tilt(3,1)) return move(id,0);
        if (pressed(0x400) || tilt(3,-1)) return move(id,1);
        if (mem.s32(selected + 44) > 0) return adjust(selected);
        if (pressed(0x100) || tilt(2,1)) return move(id,3);
        if (pressed(0x200) || tilt(2,-1)) return move(id,2);
        return 0;
    }
};

} // namespace

void initialize_menu_page(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 64, 40, 4};
    ctx->r2 = Page{{mem,*ctx}}.load();
}

void release_menu_page(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 24, 2};
    Calls os{mem,*ctx};
    if (const auto data = mem.u32(music_data)) {
        os.call(0x80039FBC, data, mem.u32(music_handle), 0);
        mem.put32(music_data,0);
        mem.put32(music_handle,0);
    }
    if (mem.u32(panel_count)) {
        unsigned i = 0;
        do {
            const auto offset = i * panel_stride;
            const auto panel = mem.u32(panels) + offset;
            ctx->r3 = extend(panel);
            if (!mem.u32(panel + 28)) {
                const auto resources = mem.u32(assets);
                os.call(revision(0x80060740,0x80060790), resources, mem.u32(panel + 24));
                mem.put32(mem.u32(panels) + offset + 24,0);
            }
            ++i;
        } while (i < mem.u32(panel_count));
    }
    reset_layout(mem);
    ctx->r2 = 0;
}

void navigate_menu_page(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 56, 16, 9};
    Calls os{mem,*ctx};
    uint32_t id = ctx->r4, destination = 0;
    const uint32_t direction = ctx->r5;
    os.call(0x8004D670);
    const uint32_t initial = ctx->r2;
    auto cursor = initial;
    ctx->r3 = 1;
    for (;;) {
        if (direction < 4) id = mem.u32(cursor + 68 + 4*direction);
        os.call(0x8004D670,id);
        if (!ctx->r2) os.call(0x8004D69C,id);
        cursor = ctx->r2;
        if (!cursor) break;
        if (mem.u32(cursor + 4) && mem.u32(cursor)) {
            destination = id;
            if (cursor != initial) os.call(play_sound,0,0xAF,0,unit);
            ctx->r3 = 1;
            break;
        }
        ctx->r3 = 1;
    }
    os.call(0x8004D670,destination);
    if (ctx->r2 && (mem.u32(ctx->r2 + 84) & 4)) mem.put32(ctx->r2 + 88,10);
    ctx->r2 = extend(destination);
}

void read_menu_input(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 16, 4};
    Navigation controls{{mem,*ctx}, uint32_t(ctx->r4), uint32_t(ctx->r5)};
    int event = controls.read();
    if (!event) {
        ctx->r3 = 3;
        if ((mem.u32(clock_ticks) & 3) == 3) event = -4;
    }
    ctx->r2 = extend(event);
}

} // namespace recovered
