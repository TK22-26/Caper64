#pragma once
#include "scene.hpp"
#include <array>

namespace recovered::collision {
using namespace scene;

constexpr Address squared = revision(0x800577B0,0x80057800);
constexpr Address length = revision(0x80056CF4,0x80056D44);
constexpr Address to_local = revision(0x80056CB0,0x80056D00);
constexpr Address to_world = revision(0x800577F0,0x80057840);
constexpr Address relative_basis = revision(0x80056BE4,0x80056C34);
constexpr Address compare_pair = revision(0x8005D178,0x8005D1C8);
constexpr Address closest_sphere = revision(0x8005D29C,0x8005D2EC);
constexpr Address closest_box = revision(0x8005D4A0,0x8005D4F0);
constexpr Address test_spheres = revision(0x8005D65C,0x8005D6AC);
constexpr Address test_sphere_box = revision(0x8005D6E8,0x8005D738);
constexpr Address test_boxes = revision(0x8005D884,0x8005D8D4);
constexpr Address contact = revision(0x8005DC88,0x8005DCD8);
constexpr Address update_motion = revision(0x8005BA94,0x8005BAE4);

struct Point {
    uint32_t x,y,z;
    static Point read(Memory m, Address p) { return {m.u32(p),m.u32(p+4),m.u32(p+8)}; }
    void write(Memory m, Address p) const { m.put32(p,x); m.put32(p+4,y); m.put32(p+8,z); }
    uint32_t sum() const { return x+y+z; }
};

inline void subtract(Frame& f, Address a, Address b, Address result) {
    for (unsigned i=0; i<12; i+=4) {
        const auto left = f.mem.u32(a+i);
        const auto right = f.mem.u32(b+i);
        f.mem.put32(result+i,left-right);
        f.cpu.r3 = extend(right);
    }
}
} // namespace recovered::collision
