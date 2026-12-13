#pragma once
#include "scene.hpp"

namespace recovered::graphics {
using namespace scene;
constexpr Address camera = revision(0x800C0900,0x800C0960);
constexpr Address view = revision(0x800BB918,0x800BB978);
constexpr Address eye = view+0x30;
constexpr Address facing = revision(0x800BFB40,0x800BFBA0);
constexpr Address command_cursor = revision(0x800C0264,0x800C02C4);
constexpr Address matrix_cursor = revision(0x800BB9C0,0x800BBA20);
constexpr Address vertex_cursor = revision(0x80095B98,0x80095BF8);
constexpr Address vertex_base = revision(0x80095BA0,0x80095C00);
constexpr Address frame_index = revision(0x800BAF20,0x800BAF80);
constexpr Address bucket_heads = revision(0x800B3158,0x800B31B8);
constexpr Address identity = revision(0x80055AE0,0x80055B30);
constexpr Address transpose = revision(0x800589D0,0x80058A20);
constexpr Address pack_affine = revision(0x80057DE0,0x80057E30);
constexpr Address draw_sphere_bounds = revision(0x80059B60,0x80059BB0);
constexpr Address draw_box_bounds = revision(0x8005A0BC,0x8005A10C);

inline std::array<uint32_t,4> copy_matrix(Memory m, Address src, Address dst) {
    std::array<uint32_t,4> row;
    for (unsigned off=0; off<64; off+=16) {
        for (unsigned i=0; i<4; ++i) row[i] = m.u32(src+off+4*i);
        for (unsigned i=0; i<4; ++i) m.put32(dst+off+4*i,row[i]);
    }
    return row;
}

struct DisplayList {
    Memory mem;
    Address cursor;
    explicit DisplayList(Memory m) : mem(m), cursor(m.u32(command_cursor)) {}
    void emit(uint32_t op, uint32_t operand) {
        mem.put32(command_cursor,cursor+8);
        mem.put32(cursor,op);
        mem.put32(cursor+4,operand);
        cursor += 8;
    }
    void sync() { emit(0xe7000000,0); }
    void matrix(Address address, bool load) {
        emit(load ? 0xda380003 : 0xda380001,address-0x80000000u);
    }
};
} // namespace recovered::graphics
