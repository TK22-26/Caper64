#include "collision.hpp"

namespace recovered {
using namespace collision;

namespace {
struct ClosestPair {
    Address valid, first, second;

    void consider(Frame& f, Address query, Address candidate) const {
        if (f.mem.u32(valid)) {
            f.call(compare_pair,first,second,query,candidate);
            return;
        }
        Point::read(f.mem,query).write(f.mem,first);
        const auto point = Point::read(f.mem,candidate);
        point.write(f.mem,second);
        f.mem.put32(valid,1);
        f.cpu.r2 = 1;
        f.cpu.r3 = extend(point.y);
    }
};

uint32_t clamp_to_face(uint32_t coordinate, uint32_t extent) {
    if (int32_t(coordinate)>int32_t(extent)) return extent;
    if (int32_t(coordinate)<int32_t(0u-extent)) return 0u-extent;
    return coordinate;
}

uint32_t squared_gap(uint32_t coordinate, uint32_t extent) {
    const uint32_t gap = coordinate-clamp_to_face(coordinate,extent);
    return gap*gap;
}

uint32_t scaled_component(uint32_t value,uint32_t radius,uint32_t distance) {
    const int32_t product = int32_t(value*radius);
    if (distance==0) { do_break(7); return 0; }
    if (distance==0xffffffff && product==INT32_MIN) { do_break(6); return 0; }
    return uint32_t(product/int32_t(distance));
}
} // namespace

void contact_keep_nearest(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,72,48,4};
    const auto m = f.mem;
    const Address a = uint32_t(ctx->r4), b = uint32_t(ctx->r5);
    const Address c = uint32_t(ctx->r6), d = uint32_t(ctx->r7);
    const Address previous = f.sp+16, candidate = f.sp+32;
    subtract(f,b,a,previous);
    subtract(f,d,c,candidate);
    f.call(squared,previous,previous);
    f.call(squared,candidate,candidate);
    const uint32_t proposed = Point::read(m,candidate).sum();
    const uint32_t current = Point::read(m,previous).sum();
    ctx->r3 = extend(current);
    ctx->r2 = 0;
    if (int32_t(proposed)<int32_t(current)) {
        Point::read(m,c).write(m,a);
        const Point endpoint = Point::read(m,d);
        endpoint.write(m,b);
        ctx->r3 = extend(endpoint.y);
        ctx->r2 = 1;
    }
}

void contact_nearest_sphere(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,80,48,6};
    const auto m = f.mem;
    const Address query = uint32_t(ctx->r4), center = uint32_t(ctx->r5);
    const uint32_t radius = uint32_t(ctx->r6);
    const ClosestPair result{uint32_t(ctx->r7),m.u32(f.sp+96),m.u32(f.sp+100)};
    const Address relative = f.sp+16, nearest = f.sp+32;
    subtract(f,query,center,relative);
    const uint32_t distance = f.call(length,relative);
    if (int32_t(distance)<=int32_t(radius)) {
        const auto point = Point::read(m,query);
        point.write(m,nearest);
        ctx->r3 = extend(point.y);
    } else {
        const auto vector = Point::read(m,relative);
        const Point projected{scaled_component(vector.x,radius,distance),
                              scaled_component(vector.y,radius,distance),
                              scaled_component(vector.z,radius,distance)};
        ctx->r3 = extend(projected.x);
        m.put32(nearest,m.u32(center)+projected.x);
        m.put32(nearest+4,m.u32(center+4)+projected.y);
        m.put32(nearest+8,m.u32(center+8)+projected.z);
    }
    result.consider(f,query,nearest);
}

void contact_nearest_box(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,96,64,7};
    const auto m = f.mem;
    const Address query = uint32_t(ctx->r4), center = uint32_t(ctx->r5);
    const Address extents = uint32_t(ctx->r6), basis = uint32_t(ctx->r7);
    const ClosestPair result{m.u32(f.sp+112),m.u32(f.sp+116),m.u32(f.sp+120)};
    const Address local = f.sp+16, nearest = f.sp+32, relative = f.sp+48;
    subtract(f,query,center,relative);
    f.call(to_local,basis,relative,local);
    for (unsigned i=0; i<12; i+=4) {
        const auto coordinate = m.u32(local+i);
        m.put32(relative+i,clamp_to_face(coordinate,m.u32(extents+i)));
        ctx->r3 = extend(coordinate);
    }
    f.call(to_world,basis,relative,nearest);
    for (unsigned i=0; i<12; i+=4) {
        const auto value = m.u32(nearest+i);
        const auto offset = m.u32(center+i);
        m.put32(nearest+i,value+offset);
        ctx->r3 = extend(offset);
    }
    result.consider(f,query,nearest);
}

void contact_test_spheres(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,48,32,2};
    const Address delta = f.sp+16;
    const uint32_t reach = uint32_t(ctx->r6)+uint32_t(ctx->r7);
    subtract(f,uint32_t(ctx->r4),uint32_t(ctx->r5),delta);
    f.call(squared,delta,delta);
    const auto squares = Point::read(f.mem,delta);
    ctx->r2 = squares.sum()<reach*reach;
    ctx->r3 = extend(squares.y);
}

void contact_test_sphere_box(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,64,48,2};
    const auto m = f.mem;
    const Address extents = uint32_t(ctx->r7);
    const uint32_t radius = uint32_t(ctx->r6);
    const Address local = f.sp+16, delta = f.sp+32;
    subtract(f,uint32_t(ctx->r4),uint32_t(ctx->r5),delta);
    f.call(to_local,m.u32(f.sp+80),delta,local);

    // First reject a strict separation (including tangency) on each
    // principal axis. Then test the remaining corner/edge distance.
    ctx->r2 = 0;
    uint32_t gap = 0;
    for (unsigned i=0; i<12; i+=4) {
        const uint32_t coordinate = m.u32(local+i);
        const uint32_t extent = m.u32(extents+i);
        if (i) ctx->r3 = extend(coordinate+radius);
        if (int32_t(coordinate+radius)<=int32_t(0u-extent) ||
            int32_t(coordinate-radius)>=int32_t(extent)) return;
        if (i==0) gap = squared_gap(coordinate,extent);
    }
    for (unsigned i=4; i<12; i+=4) {
        const uint32_t extent = m.u32(extents+i);
        const uint32_t coordinate = m.u32(local+i);
        gap += squared_gap(coordinate,extent);
        ctx->r3 = extend(coordinate);
    }
    ctx->r2 = int32_t(gap)<=int32_t(radius*radius);
}
} // namespace recovered
