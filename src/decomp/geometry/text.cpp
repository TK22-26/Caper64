#include "display.h"

namespace recovered {
using namespace geometry;
namespace {

struct Font {
    Memory mem;
    uint32_t base;

    uint32_t atlas() const { return mem.u32(base + 16); }
    uint8_t first() const { return mem.u8(base); }
    uint8_t last() const { return mem.u8(base + 1); }
    uint32_t glyph(uint8_t index) const { return mem.u32(base + 20) + index * 20; }
};

} // namespace

void glyph_width(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Font font{mem, uint32_t(ctx->r4)};
    const auto first = font.first();
    const auto code = uint8_t(ctx->r5);
    ctx->r3 = code;
    ctx->r2 = 0;
    if (code < first || code > font.last()) return;
    ctx->r3 = extend(font.glyph(code - first));
    ctx->r2 = extend(mem.u32(ctx->r3 + 8));
}

void text_span_width(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Font font{mem, uint32_t(ctx->r4)};
    const uint32_t text = ctx->r5, length = ctx->r6;
    uint32_t width = 0;
    if (length) {
        const auto first = font.first();
        for (unsigned i = 0; i < length; ++i) {
            const auto code = mem.u8(text + i);
            ctx->r3 = code;
            if (code < first || code > font.last()) continue;
            ctx->r3 = code - first;
            width += mem.u32(font.glyph(ctx->r3) + 8);
        }
    }
    ctx->r2 = extend(width);
}

void text_line_width(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Font font{mem, uint32_t(ctx->r4)};
    auto text = uint32_t(ctx->r5);
    uint32_t width = 0;
    auto code = mem.u8(text);
    if (code) {
        const auto first = font.first();
        do {
            if (code >= first && code <= font.last()) width += mem.u32(font.glyph(code - first) + 8);
            code = mem.u8(++text);
        } while (code);
    }
    ctx->r2 = extend(width);
    ctx->r3 = 0;
}

void draw_font_line(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 80, 40, 8};
    const auto font = ctx->r4, x = ctx->r5, y = ctx->r6, text = ctx->r7;
    uint8_t color[4];
    for (unsigned i = 0; i < 4; ++i) color[i] = mem.u8(frame.base + 99 + i * 4);
    ctx->r4 = text;
    invoke(revision(0x80076480,0x800764D0), ram, ctx);
    ctx->r4 = font;
    ctx->r5 = x;
    ctx->r6 = y;
    ctx->r7 = text;
    mem.put32(frame.base + 16, ctx->r2);
    for (unsigned i = 0; i < 4; ++i) mem.put32(frame.base + 20 + i * 4, color[i]);
    invoke(revision(0x80067ED0,0x80067F20), ram, ctx);
}

void load_rom_block(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 3};
    const auto source = ctx->r4, bytes = ctx->r5;
    ctx->r4 = bytes;
    invoke(0x80054CAC, ram, ctx);
    const auto buffer = ctx->r2;
    if (buffer) {
        ctx->r4 = source;
        ctx->r5 = buffer;
        ctx->r6 = bytes;
        invoke(0x80054A40, ram, ctx);
    }
    ctx->r2 = buffer;
}

void load_glyph_tile(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Font font{mem, uint32_t(ctx->r4)};
    const auto index = uint8_t(ctx->r5);
    const auto glyph = font.glyph(index);
    const auto atlas = font.atlas();
    const uint32_t height = uint16_t(mem.u32(glyph) + mem.u32(glyph + 4));
    const auto size = mem.u8(atlas + 6) & 15;
    const uint32_t width = mem.u16(glyph + 10);
    // Four-bit glyphs are loaded as bytes and sampled as nibbles.
    const uint32_t load_size = size <= 1 ? 0x80000 : 0x100000;
    const uint32_t sample_size = size == 0 ? 0 : load_size;
    const uint32_t pitch = size == 0 ? (width + 1) / 2 : size == 1 ? width + 1 : (width + 1) * 2;
    const uint32_t line = (((pitch + 7) >> 3) & 0x1ff) << 9;
    DisplayList dl{mem};
    const auto source = font.atlas();
    const auto format = texture_format(mem.u8(source + 6));
    const uint32_t stride = mem.u16(source) >> (size == 0 ? 1 : 0);
    dl.emit(0xFD000000 | load_size | format | ((stride - 1) & 4095), font.atlas() + 0x80000008u);
    auto tile = [&](uint32_t pixel_size) {
        const auto fmt = texture_format(mem.u8(font.atlas() + 6));
        return 0xF5000000 | fmt | line | pixel_size;
    };
    auto corner = [&](unsigned step, bool end) {
        const auto record = font.glyph(index);
        const auto x = mem.u32(record + 12) + (end ? width : 0);
        const auto y = mem.u32(record + 16) + (end ? height : 0);
        return texel_pair(x * step, y * 4);
    };
    dl.emit(tile(load_size), 0x07080200);
    dl.emit(0xE6000000);
    const auto step = size == 0 ? 2u : 4u;
    const auto origin = corner(step, false);
    dl.emit(0xF4000000 | origin, 0x07000000 | corner(step, true));
    dl.sync();
    dl.emit(tile(sample_size), 0x00080200);
    const auto start = corner(4, false);
    dl.emit(0xF2000000 | start, corner(4, true));
    DisplayList final{mem};
    ctx->r2 = extend(final.next);
    ctx->r3 = extend(pipe_sync);
    final.sync();
}

namespace {

constexpr auto last_atlas = global(0x800BB9E0);
constexpr auto last_command = global(0x800C06AC);
constexpr auto drawn = global(0x800C02F8);

bool bind_font(Font font, recomp_context& cpu) {
    Memory mem = font.mem;
    const auto atlas = font.atlas();
    const auto descriptor = mem.u8(atlas + 6);
    const unsigned size = descriptor & 15;
    const bool palette = size < 2 && (descriptor >> 4) == 0;
    const bool cached = mem.u32(last_atlas) == atlas && mem.u32(last_command) == mem.u32(display_head);
    auto byte_count = [&](uint32_t texture) {
        return uint32_t(mem.u16(texture + 2)) * mem.u16(texture + 4);
    };
    const int capacity = palette ? 2048 : 4096;
    if (cached) return int32_t(byte_count(atlas)) <= capacity;

    DisplayList dl{mem};
    mem.put32(last_atlas, atlas);
    dl.emit(call_list, global(0x90050));
    const bool fits = int32_t(byte_count(font.atlas())) <= capacity;
    if (fits) {
        // A single block covers this atlas. Larger fonts upload one glyph
        // at a time, grouping repeated characters to reuse each tile.
        const auto format = texture_format(descriptor);
        cpu.r7 = extend(format);
        dl.emit(0xFD100000 | format, font.atlas() + 0x80000008u);
        dl.emit(0xF5100000 | format, 0x07080200);
        dl.emit(0xE6000000);
        const auto source = font.atlas();
        const uint32_t pitch = mem.u16(source + 2);
        const uint32_t rows = mem.u16(source + 4);
        const uint32_t words = pitch / 8;
        if (!words) {
            do_break(!palette ? revision(0x80068388,0x800683D8) :
                     size ? revision(0x800681C0,0x80068210) : revision(0x80068084,0x800680D4));
            return false;
        }
        const int32_t last = (int32_t(pitch * rows) >> 1) - 1;
        const unsigned dxt = (words + 2047) / words;
        dl.emit(0xF3000000, 0x07000000 | texel_pair(last < 2048 ? last : 2047, dxt));
        dl.sync();
        const auto line = ((mem.u16(font.atlas() + 2) >> 3) & 0x1ff) << 9;
        dl.emit(0xF5000000 | format | ((size & 3) << 19) | line, 0x80200);
        const auto texture = font.atlas();
        dl.emit(0xF2000000, rectangle_xy(mem.u16(texture) - 1, mem.u16(texture + 4) - 1));
    }
    if (palette) {
        DisplayList lookup{mem};
        lookup.emit(0xE3001001, 0x8000);
        const auto texture = font.atlas();
        lookup.emit(0xFD100000, texture + byte_count(texture) + 0x80000008u);
        lookup.emit(0xE8000000);
        lookup.emit(0xF5000100, 0x07000000);
        lookup.emit(0xE6000000);
        lookup.emit(0xF0000000, size == 0 ? 0x0703C000 : 0x073FC000);
        lookup.sync();
        cpu.r7 = extend(0xF5000100);
    }
    DisplayList enable{mem};
    enable.emit(0xD7000002, 0x80008000);
    return fits;
}

void draw_glyph(Font font, recomp_context& cpu, uint8_t index, uint32_t x, uint32_t y) {
    Memory mem = font.mem;
    const auto metrics = font.glyph(index);
    DisplayList dl{mem};
    const auto width = mem.u32(metrics + 8);
    const auto height = mem.u32(metrics) + mem.u32(metrics + 4);
    dl.emit(0xE4000000 | clipped_corner(x + width, y + height), clipped_corner(x,y));
    const auto tile = font.glyph(index);
    const int32_t x4 = int16_t(x * 4), y4 = int16_t(y * 4);
    const uint32_t s = mem.u32(tile + 12) << 5, t = mem.u32(tile + 16) << 5;
    const uint32_t u = x4 < 0 ? s - x4 * 8 : s;
    const uint32_t v = int32_t(y * 4) < 0 && y4 < 0 ? t - y4 * 8 : t;
    dl.emit(0xE1000000, texture_coords(u,v));
    cpu.r6 = extend(t);
    cpu.r7 = extend(dl.next);
    DisplayList derivatives{mem};
    derivatives.emit(0xF1000000, 0x04000400);
}

} // namespace

void draw_font_span(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 80, 40, 9};
    const Font font{mem, uint32_t(ctx->r4)};
    uint32_t pen = ctx->r5;
    const uint32_t count = mem.u32(frame.base + 96);
    const auto red = mem.u8(frame.base + 103), green = mem.u8(frame.base + 107);
    const auto blue = mem.u8(frame.base + 111), alpha = mem.u8(frame.base + 115);
    mem.put32(frame.base + 20, ctx->r6);
    mem.put32(frame.base + 28, ctx->r7);
    const bool resident = bind_font(font, *ctx);
    DisplayList render{mem};
    render.emit(render_mode, alpha == 255 ? 0x0F0A7008 : 0x00504240);
    DisplayList tint{mem};
    tint.emit(primitive_color, rgba(red,green,blue,alpha));
    tint.sync();
    ctx->r4 = extend(drawn);
    ctx->r5 = 512;
    ctx->r6 = 0;
    invoke(revision(0x80059830,0x80059880), ram, ctx);
    auto advance = [&](uint8_t index) { return mem.u32(font.glyph(index) + 8); };
    if (count) {
        const auto text = mem.u32(frame.base + 28);
        for (uint32_t i = 0; i < count; ++i) {
            const auto code = mem.u8(text + i), first = font.first();
            if (code < first || code > font.last()) continue;
            const auto index = uint8_t(code - first);
            if (code == ' ' || mem.u8(drawn + i)) {
                pen += advance(index);
                continue;
            }
            mem.put8(drawn + i, 1);
            const auto glyph = font.glyph(index);
            const auto y = mem.u32(frame.base + 20) - mem.u32(glyph);
            if (!resident) {
                ctx->r4 = extend(font.base);
                ctx->r5 = index;
                invoke(revision(0x80067838,0x80067888), ram, ctx);
            }
            draw_glyph(font, *ctx, index, pen, y);
            pen += advance(index);
            if (!resident && i + 1 < count) {
                const auto line = mem.u32(frame.base + 28);
                auto x = pen;
                for (uint32_t j = i + 1; j < count; ++j) {
                    const auto later = uint8_t(mem.u8(line + j) - font.first());
                    if (later == index && !mem.u8(drawn + j)) {
                        mem.put8(drawn + j, 1);
                        const auto top = mem.u32(font.glyph(later));
                        const auto baseline = mem.u32(frame.base + 20);
                        draw_glyph(font, *ctx, later, x, baseline - top);
                    }
                    x += advance(later);
                }
            }
        }
    }
    DisplayList end{mem};
    ctx->r2 = extend(end.next);
    ctx->r3 = extend(pipe_sync);
    end.sync();
    mem.put32(last_command, end.next);
}

} // namespace recovered
