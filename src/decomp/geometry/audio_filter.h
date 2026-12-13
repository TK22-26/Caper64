#pragma once
#include "geometry.h"

namespace recovered::audio {
using namespace geometry;

constexpr auto adpcm_pull = revision(0x800728D0,0x80072920);
constexpr auto pcm_pull = revision(0x80072D14,0x80072D64);
constexpr auto decode_block = revision(0x8007325C,0x800732AC);
constexpr auto envelope_pull = revision(0x80073AC4,0x80073B14);
constexpr auto envelope_rate = revision(0x80073E9C,0x80073EEC);
constexpr auto pan_table = revision(0x80090800,0x80090860);

constexpr unsigned adpcm = 0x01000000, silence = 0x02000000, mixer = 0x03000000;
constexpr unsigned load_samples = 0x04000000, set_buffer = 0x08000000;
constexpr unsigned set_volume = 0x09000000, move_samples = 0x0a000000;
constexpr unsigned load_book = 0x0b000000, set_loop = 0x0f000000;
constexpr unsigned physical = 0x1fffffff, operand = 0xffffff;

inline uint32_t halves(uint32_t high, uint32_t low) { return (high << 16) | uint16_t(low); }
inline uint32_t positive(uint32_t samples) { return int32_t(samples) > 0 ? samples : 0; }
inline uint32_t shorter(uint32_t x,uint32_t y) { return x < y ? x : y; }

struct CommandList {
    Memory mem;
    uint32_t next;
    void append(uint32_t op,uint32_t value) {
        mem.put32(next,op);
        mem.put32(next+4,value);
        next += 8;
    }
    void clear(uint32_t at,uint32_t bytes) {
        append(silence | (at & operand),bytes);
    }
    void move(uint32_t from,uint32_t to,uint32_t bytes) {
        append(move_samples | (from & operand),halves(to,bytes));
    }
    void load(uint32_t address,uint32_t destination,uint32_t bytes) {
        // The RSP load includes an extra eight bytes even for aligned lengths.
        append(set_buffer | uint16_t(destination),(bytes + 8) & 0xfff8);
        append(load_samples,address & ~7u);
    }
};

} // namespace recovered::audio
