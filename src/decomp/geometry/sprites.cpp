#include "display.h"

namespace recovered {
using namespace geometry;
namespace {

struct Sprite {
    Memory mem;
    uint32_t base;
    uint8_t descriptor;

    uint32_t width() const { return mem.u16(base); }
    uint32_t pitch() const { return mem.u16(base + 2); }
    uint32_t height() const { return mem.u16(base + 4); }
    unsigned depth() const { return descriptor & 15; }
    uint32_t format() const { return texture_format(descriptor); }
    bool indexed() const { return descriptor < 2; }
};

struct DrawMode {
    bool translucent, modulate, filter;
    uint32_t color;
};

enum class Tint { ambient, explicit_rgba };

DrawMode sprite_mode(Memory mem, uint32_t frame, Tint tint) {
    if (tint == Tint::ambient) {
        const auto color = mem.u32(global(0x800B5874));
        const auto alpha = mem.u8(frame + 111);
        const auto rgba32 = rgba(mem.u8(color), mem.u8(color + 1), mem.u8(color + 2), alpha);
        return {mem.u32(frame + 112) != 0, mem.u32(frame + 116) != 0,
                mem.u32(frame + 120) != 0, rgba32};
    }
    const auto alpha = mem.u8(frame + 135);
    const auto color = rgba(mem.u8(frame + 123), mem.u8(frame + 127), mem.u8(frame + 131), alpha);
    return {mem.u32(frame + 108) != 0 || alpha != 255, mem.u32(frame + 112) != 0,
            mem.u32(frame + 116) != 0, color};
}

void sprite_state(Sprite image, DrawMode mode) {
    DisplayList initial{image.mem};
    initial.sync();
    initial.emit(cycle_type);
    initial.emit(0xE3001201, mode.filter ? 0x2000 : 0);
    DisplayList setup{image.mem};
    setup.emit(0xE3001001);
    setup.emit(0xE3000F00);
    setup.emit(0xD9FDFBFE);
    setup.emit(set_geometry, 0x00200004);
    setup.emit(0xE3000C00);
    if (image.indexed()) {
        const auto palette = image.base + 8 + image.height() * image.pitch();
        setup.emit(0xE3001001, 0x8000);
        setup.emit(0xFD100000, palette - 0x80000000u);
        setup.emit(0xE8000000);
        setup.emit(0xF5000100, 0x07000000);
        setup.emit(0xE6000000);
        setup.emit(0xF0000000, image.depth() == 0 ? 0x0703C000 : 0x073FC000);
        setup.sync();
    }
    DisplayList shading{image.mem};
    shading.emit(primitive_color, mode.color);
    if (mode.translucent) shading.emit(render_mode, 0x00504340);
    if (mode.modulate) shading.emit(0xFC119623, 0xFF2FFFFF);
    else shading.emit(0xFC11FE23, 0xFFFFF7FB);
    if (!mode.translucent) shading.emit(render_mode, mode.modulate ? 0x0F0A7008 : 0x0F0A4000);
    DisplayList{image.mem}.sync();
}

void upload_rows(Sprite image, unsigned offset, unsigned rows, uint32_t frame, Tint tint) {
    DisplayList dl{image.mem};
    const auto cached = image.mem.u32(frame + 44);
    const auto source = tint == Tint::ambient ? 0xFD100000 | image.format() : cached;
    const auto parameters = tint == Tint::ambient ? cached : 0x07080200u;
    dl.emit(source, image.base + offset - 0x80000000u);
    dl.emit(0xF5100000 | image.format(), parameters);
    dl.emit(0xE6000000);
    const auto last = (image.pitch() * rows >> 1) - 1;
    dl.emit(0xF3000000, 0x07000000 | ((last < 2048 ? last : 2047) << 12));
    dl.sync();
    const auto line = ((image.pitch() >> 3) & 511) << 9;
    const auto size = image.depth() == 0 ? 0u : image.depth() == 1 ? 0x80000u : 0x100000u;
    dl.emit(0xF5000000 | image.format() | size | line, 0x80200);
    dl.emit(0xF2000000, rectangle_xy(image.width() - 1, rows - 1));
}

void draw_rows(Memory mem, uint32_t frame, unsigned row, unsigned rows, Tint tint, int16_t scale) {
    const auto vertical = mem.u32(frame + 104);
    if (!vertical) {
        do_break(tint == Tint::ambient ? revision(0x80061D0C,0x80061D5C) :
                                        revision(0x800626D8,0x80062728));
        return;
    }
    const auto height = (rows << 10) / vertical;
    DisplayList dl{mem};
    dl.sync();
    dl.emit(0xD7000002, 0x80008000);
    dl.sync();
    const auto top = row + mem.u32(frame + 4);
    const auto left = mem.u32(frame + 36);
    const auto right = mem.u32(frame + 28);
    const int32_t x = int16_t(left);
    const auto corner = ((x < 0 ? 0 : left & 0xffc) << 12) | clipped_corner(0,top);
    dl.emit(0xE4000000 | right | clipped_corner(0, top + height), corner);
    // The clipped left edge advances S in 10.5 texture units. Negative
    // scales retain the reversed sampling direction.
    const int32_t clipped = x < 0 ? (x * scale) >> 7 : 0;
    dl.emit(0xE1000000, uint32_t(-clipped) << 16);
}

void draw_sprite(Memory mem, recomp_context& cpu, Tint tint) {
    const uint32_t frame = cpu.r29 - 88;
    const uint32_t image_address = cpu.r4, x = cpu.r5;
    const std::array<gpr*,9> saved{&cpu.r16,&cpu.r17,&cpu.r18,&cpu.r19,&cpu.r20,
                                   &cpu.r21,&cpu.r22,&cpu.r23,&cpu.r30};
    for (unsigned i = 0; i < saved.size(); ++i) mem.put32(frame + 48 + i*4, *saved[i]);
    mem.put32(frame + 4, cpu.r6);
    mem.put32(frame + 12, cpu.r7);
    const Sprite image{mem, image_address, mem.u8(image_address + 6)};
    sprite_state(image, sprite_mode(mem, frame, tint));

    // Texture memory holds 4096 bytes, half of which is reserved for the
    // lookup table on indexed images. Each full strip has an even row count.
    const auto pitch = image.pitch();
    if (!pitch) {
        do_break(tint == Tint::ambient ? revision(0x8006195C,0x800619AC) :
                                        revision(0x80062328,0x80062378));
        return;
    }
    const auto capacity = ((image.indexed() ? 2048u : 4096u) / pitch) & ~1u;
    mem.put32(frame + 20, capacity * image.pitch());
    const auto width = image.width(), horizontal = mem.u32(frame + 12), rows = image.height();
    if (!horizontal) {
        do_break(tint == Tint::ambient ? revision(0x800619B0,0x80061A00) :
                                        revision(0x8006237C,0x800623CC));
        return;
    }
    const auto pixels = (width << 10) / horizontal;
    if (rows) {
        mem.put32(frame + 44, tint == Tint::ambient ? 0x07080200 : 0xFD100000 | image.format());
        mem.put32(frame + 36, x * 4);
        const auto scale = int16_t(mem.u32(frame + 12));
        mem.put32(frame + 28, clipped_corner(x + pixels,0));
        uint32_t source = 8;
        for (unsigned row = 0; row < rows; ) {
            const auto count = rows - row < capacity ? rows - row : capacity;
            upload_rows(image, source, count, frame, tint);
            draw_rows(mem, frame, row, count, tint, scale);
            source += mem.u32(frame + 20);
            DisplayList finish{mem};
            const auto ds = mem.u32(frame + 12), dt = mem.u32(frame + 104);
            finish.emit(0xF1000000, texture_coords(ds,dt));
            finish.sync();
            row += count;
        }
    }
    DisplayList restore{mem};
    cpu.r3 = extend(restore.next);
    cpu.r2 = global(0x8FFD0);
    restore.emit(call_list, cpu.r2);
    for (unsigned i = saved.size(); i > 0; --i)
        *saved[i-1] = extend(mem.u32(frame + 48 + (i-1)*4));
}

} // namespace

void draw_ambient_sprite(uint8_t* ram, recomp_context* ctx) {
    draw_sprite({ram, __func__}, *ctx, Tint::ambient);
}

void draw_tinted_sprite(uint8_t* ram, recomp_context* ctx) {
    draw_sprite({ram, __func__}, *ctx, Tint::explicit_rgba);
}

} // namespace recovered
