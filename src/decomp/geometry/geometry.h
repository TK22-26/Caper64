#pragma once
#include "bridge.hpp"
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>

namespace recovered::geometry {

constexpr uint32_t triangle_list = revision(0x800B05E0, 0x800B0640);
constexpr uint32_t triangle_stride = 132;

struct Calls {
    Memory mem;
    recomp_context& cpu;

    // Calls that supply fewer than four integer arguments leave later slots live.
    void call(uint32_t entry) const { invoke(entry, mem.ram, &cpu); }
    void call(uint32_t entry, uint32_t a) const {
        cpu.r4 = extend(a);
        call(entry);
    }
    void call(uint32_t entry, uint32_t a, uint32_t b) const {
        cpu.r5 = extend(b);
        call(entry, a);
    }
    void call(uint32_t entry, uint32_t a, uint32_t b, uint32_t c) const {
        cpu.r6 = extend(c);
        call(entry, a, b);
    }
    void call(uint32_t entry, uint32_t a, uint32_t b, uint32_t c, uint32_t d) const {
        cpu.r7 = extend(d);
        call(entry, a, b, c);
    }
};

struct Triangle {
    uint32_t base;
    uint32_t vertex(unsigned i) const { return base + 16 + (i % 3) * 12; }
    uint32_t normal(unsigned i) const { return base + 52 + i * 8; }
    uint32_t neighbor(unsigned i) const { return base + 120 + i * 2; }
    uint32_t link(unsigned i) const { return base + 126 + i * 2; }
};

struct Vec3i {
    int32_t x, y, z;
};

struct Vec3f {
    float x, y, z;
};

inline Vec3i integer_vector(Memory memory, uint32_t address) {
    return {memory.s32(address), memory.s32(address + 4), memory.s32(address + 8)};
}

inline Vec3f float_vector(Memory memory, uint32_t address) {
    return {memory.f32(address), memory.f32(address + 4), memory.f32(address + 8)};
}

inline Vec3f as_float(Vec3i v) {
    return {float(v.x), float(v.y), float(v.z)};
}

inline void store(Memory memory, uint32_t address, Vec3i value) {
    memory.put32(address, value.x);
    memory.put32(address + 4, value.y);
    memory.put32(address + 8, value.z);
}

inline void store(Memory memory, uint32_t address, Vec3f value) {
    memory.putf(address, value.x);
    memory.putf(address + 4, value.y);
    memory.putf(address + 8, value.z);
}

inline void preserve_double(Memory memory, uint32_t address, fpr reg) {
    scooby_memory_write(memory.ram, extend(address), 8, reg.u64, memory.caller);
}

inline double read_double(Memory memory, uint32_t address) {
    return std::bit_cast<double>(load_doubleword(memory.ram, extend(address), 0));
}

// Many of these routines spill a contiguous range of preserved GPRs and
// paired FPRs around nested calls. The stack is game memory, so keep those
// saves visible even in leaf cases that never call their math fallback.
struct SavedFrame {
    Memory mem;
    recomp_context& cpu;
    uint32_t base;
    unsigned bytes;
    uint32_t integer_spill, float_spill;
    unsigned integer_count, float_count;
    gpr* integers[9];
    fpr* floats[6];

    SavedFrame(Memory memory, recomp_context& context, unsigned size,
               unsigned gpr_offset, unsigned gpr_count, unsigned fp_offset = 0,
               unsigned fp_count = 0)
        : mem(memory), cpu(context), base(cpu.r29 - size), bytes(size),
          integer_spill(base + gpr_offset), float_spill(base + fp_offset),
          integer_count(gpr_count), float_count(fp_count),
          integers{&cpu.r16, &cpu.r17, &cpu.r18, &cpu.r19, &cpu.r20, &cpu.r21,
                   &cpu.r22, &cpu.r23, &cpu.r30},
          floats{&cpu.f20, &cpu.f22, &cpu.f24, &cpu.f26, &cpu.f28, &cpu.f30} {
        cpu.r29 = extend(base);
        for (unsigned i = 0; i < integer_count; ++i)
            mem.put32(integer_spill + i * 4, *integers[i]);
        mem.put32(integer_spill + integer_count * 4, cpu.r31);
        for (unsigned i = float_count; i > 0; --i)
            preserve_double(mem, float_spill + (i - 1) * 8, *floats[i - 1]);
    }
    ~SavedFrame() {
        cpu.r31 = extend(mem.u32(integer_spill + integer_count * 4));
        for (unsigned i = integer_count; i > 0; --i)
            *integers[i - 1] = extend(mem.u32(integer_spill + (i - 1) * 4));
        for (unsigned i = float_count; i > 0; --i)
            floats[i - 1]->d = read_double(mem, float_spill + (i - 1) * 8);
        cpu.r29 = extend(base + bytes);
    }
    SavedFrame(const SavedFrame&) = delete;
    SavedFrame& operator=(const SavedFrame&) = delete;
};

// Conversions use trunc.w.s. Preserve the integer-indefinite result for
// out-of-range values without invoking an out-of-domain C++ conversion.
inline int32_t truncate_word(float value) {
    return value >= -2147483648.0f && value < 2147483648.0f ? int32_t(value) : INT32_MIN;
}

// VR4300 word products and sums wrap before any subsequent signed division.
inline uint32_t product(int32_t a, int32_t b) {
    return uint32_t(a) * uint32_t(b);
}

constexpr int32_t unit = 1 << 12;
constexpr uint32_t trig_table = revision(0x80089E80, 0x80089EE0);
constexpr uint32_t arcsine_table = revision(0x8008DE80, 0x8008DEE0);

inline uint32_t angle_offset(uint32_t angle) {
    return (angle & 0xfff) * 4;
}

} // namespace recovered::geometry
