#pragma once
#include "geometry.h"

namespace recovered::geometry {

// These linked globals all move by the same amount between releases.
constexpr uint32_t global(uint32_t usa11) {
    return revision(usa11 - 0x60, usa11);
}

constexpr uint32_t display_head = global(0x800C02C4);
constexpr uint32_t frame_index = global(0x800BAF80), microcode = global(0x800BB4C4);
constexpr uint32_t display_buffers = global(0x800BB2A4), matrix_buffers = global(0x800BFDA0);
constexpr uint32_t lookat_buffers = global(0x800ADC04), viewport_buffers = global(0x800AE414);
constexpr uint32_t color_buffers = global(0x800BFB6C);
constexpr uint32_t matrix_cursor = global(0x800BBA20), lookat_cursor = global(0x800ADC00);
constexpr uint32_t set_geometry = 0xD9FFFFFF, lighting = 0x20000;
constexpr uint32_t pipe_sync = 0xE7000000, light_count = 0xDB020000;
constexpr uint32_t light_address = 0xDC08000A;
constexpr uint32_t cycle_type = 0xE3000A01, render_mode = 0xE200001C;
constexpr uint32_t fill_color = 0xF7000000, fill_rect = 0xF6000000;
constexpr uint32_t primitive_color = 0xFA000000, texture_off = 0xD7000000;
constexpr uint32_t call_list = 0xDE000000;

inline uint32_t rgba(uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
    return (r << 24) | ((g & 255) << 16) | ((b & 255) << 8) | (a & 255);
}

inline uint32_t solid_pair(unsigned r, unsigned g, unsigned b) {
    const unsigned pixel = ((r << 8) & 0xf800) | ((g << 3) & 0x7c0) | ((b >> 2) & 0x3e) | 1;
    return pixel * 0x10001;
}

inline uint32_t rectangle_xy(unsigned x, unsigned y) {
    return ((x & 0x3ff) << 14) | ((y & 0x3ff) << 2);
}

// Keep the cursor visible after every eight-byte command. Some batches
// reuse their starting address, others resume from a freshly fetched head.
struct DisplayList {
    Memory mem;
    uint32_t next;

    explicit DisplayList(Memory memory) : mem(memory), next(mem.u32(display_head)) {}
    DisplayList(Memory memory, uint32_t start) : mem(memory), next(start) {}

    void emit(uint32_t command, uint32_t argument = 0) {
        mem.put32(display_head, next + 8);
        mem.put32(next, command);
        mem.put32(next + 4, argument);
        next += 8;
    }

    void sync() { emit(pipe_sync); }
};

inline uint32_t texel_pair(uint32_t s, uint32_t t) {
    return ((s & 0xfff) << 12) | (t & 0xfff);
}

inline uint32_t texture_format(uint8_t descriptor) {
    return uint32_t((descriptor >> 4) & 7) << 21;
}

inline uint32_t clipped_corner(uint32_t x, uint32_t y) {
    auto clip = [](uint32_t v) { return int16_t(v * 4) < 0 ? 0u : (v * 4 & 0xfffu); };
    return texel_pair(clip(x), clip(y));
}

inline uint32_t texture_coords(uint32_t s, uint32_t t) {
    return (s << 16) | uint16_t(t);
}

} // namespace recovered::geometry
