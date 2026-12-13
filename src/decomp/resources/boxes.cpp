#include "collision.hpp"
#include <algorithm>

namespace recovered {
using namespace collision;

namespace {
struct Box {
    Address center;
    Address extents;
    Address basis_slot;
};

uint32_t magnitude(uint32_t value) { return int32_t(value)<0 ? 0u-value : value; }

std::array<uint32_t,3> projected_extents(Frame& f, Address basis, Address corner) {
    const auto m = f.mem;
    const Address corners = f.sp+16;
    // A box is centrally symmetric. Four corners with positive Y are
    // enough to find all three projected half-widths.
    constexpr unsigned flip[]{0,8,0};
    for (unsigned i=0; i<4; ++i) {
        if (i) {
            const Address slot = corner+flip[i-1];
            m.put32(slot,0u-m.u32(slot));
        }
        f.call(to_world,basis,corner,corners+i*12);
    }
    std::array<uint32_t,3> maximum{};
    for (unsigned i=0; i<4; ++i) {
        const Address sample = corners+i*12;
        const auto x = magnitude(m.u32(sample));
        const auto z = magnitude(m.u32(sample+8));
        m.put32(sample,x);
        const auto y = magnitude(m.u32(sample+4));
        const auto abs_x = m.s32(sample);
        m.put32(sample+8,z);
        m.put32(sample+4,y);
        maximum[0] = uint32_t(std::max(int32_t(maximum[0]),abs_x));
        maximum[1] = uint32_t(std::max(int32_t(maximum[1]),m.s32(sample+4)));
        maximum[2] = uint32_t(std::max(int32_t(maximum[2]),int32_t(z)));
    }
    return maximum;
}

bool overlap_on_axes(Frame& f, Box projected, Box reference) {
    const auto m = f.mem;
    const Address center = f.sp+64, scratch = f.sp+80, basis = f.sp+96;
    subtract(f,projected.center,reference.center,scratch);
    f.call(to_local,m.u32(reference.basis_slot),scratch,center);
    const Address base = m.u32(reference.basis_slot);
    f.call(relative_basis,base,m.u32(projected.basis_slot),basis);
    const auto extents = Point::read(m,projected.extents);
    extents.write(m,scratch);
    f.cpu.r3 = extend(extents.y);
    const auto bounds = projected_extents(f,basis,scratch);
    for (unsigned i=0; i<3; ++i) {
        const uint32_t offset = m.u32(center+4*i);
        const uint32_t limit = m.u32(reference.extents+4*i);
        f.cpu.r3 = extend(offset+bounds[i]);
        if (int32_t(offset+bounds[i])<=int32_t(0u-limit) ||
            int32_t(offset-bounds[i])>=int32_t(limit)) return false;
    }
    return true;
}
} // namespace

void contact_test_boxes(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,200,160,9};
    const Box a{uint32_t(ctx->r4),uint32_t(ctx->r6),f.sp+216};
    const Box b{uint32_t(ctx->r5),uint32_t(ctx->r7),f.sp+220};
    // Test just the game's six face normals, in the original order.
    ctx->r2 = overlap_on_axes(f,a,b) && overlap_on_axes(f,b,a);
}
} // namespace recovered
