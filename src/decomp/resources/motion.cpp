#include "collision.hpp"
#include <bit>
#include <cmath>

namespace recovered {
using namespace collision;

namespace {
constexpr Address arcsine = revision(0x80056900,0x80056950);
constexpr Address heading = revision(0x8005E570,0x8005E5C0);
constexpr Address euler = revision(0x80058A20,0x80058A70);
constexpr Address rotate = revision(0x8005E95C,0x8005E9AC);
constexpr Address transform = revision(0x80057930,0x80057980);
constexpr Address multiply = revision(0x80058620,0x80058670);
constexpr Address square_root = revision(0x800761F0,0x80076240);

uint32_t signed_half(uint32_t value) { return uint32_t(int32_t(int16_t(value))); }

void return_heading(recomp_context& cpu, uint32_t angle) {
    cpu.r3 = extend(angle);
    cpu.r2 = extend(signed_half(angle));
}

// Use the smaller component for the arcsine lookup. One quarter turn is
// 1024 units. Compare the original endpoints to choose the quadrant.
template<class T>
void finish_heading(Frame& f, T x0, T y0, T x1, T y1, bool vertical, int32_t sine) {
    uint32_t angle = f.call(arcsine,signed_half(uint32_t(sine)));
    if (vertical) angle = y0<y1 ? 1024u-angle : angle-1024u;
    else if (x1<x0) angle = (y1<y0 ? 0u-2048u : 2048u)-angle;
    return_heading(f.cpu,angle);
}

float distance_from_squared(Frame& f, float sum) {
    f.cpu.f12.fl = sum;
    const float distance = std::sqrt(sum);
    if (!std::isnan(distance)) return distance;
    f.call(square_root);
    return f.cpu.f0.fl;
}

struct RelativeMotion {
    uint32_t normal[3]{}, velocity[3]{};
    uint32_t dot = 0;

    RelativeMotion(Memory m, recomp_context& cpu, Address scratch, bool ground) {
        for (unsigned i=0; i<3; ++i) {
            if (i!=1 || !ground) {
                const auto b = m.u32(uint32_t(cpu.r6)+4*i);
                normal[i] = b-m.u32(uint32_t(cpu.r4)+4*i);
            }
            m.put32(scratch+4*i,normal[i]);
        }
        for (unsigned i=0; i<3; ++i) {
            if (i!=1 || !ground) {
                const auto a = m.u32(uint32_t(cpu.r5)+4*i);
                velocity[i] = a-m.u32(uint32_t(cpu.r7)+4*i);
            }
            m.put32(scratch+16+4*i,velocity[i]);
            if (i==2) cpu.r3 = extend(dot);
            dot += uint32_t(int32_t(velocity[i])/4096)*normal[i];
        }
    }
    bool approaching() const { return int32_t(dot)>0; }
};

uint32_t weighted(uint32_t a, uint32_t b, uint32_t weight_b) {
    const uint32_t sum = a*(256u-weight_b)+b*weight_b;
    return uint32_t(int32_t(sum)/256);
}

void resolve_motion(Frame& f, bool ground) {
    const auto m = f.mem;
    const Address normal = f.sp+16, reflected = f.sp+32, output = f.sp+48, basis = f.sp+64;
    const Address a = uint32_t(f.cpu.r5), b = uint32_t(f.cpu.r7);
    const uint32_t weight = uint32_t(int32_t(m.u32(f.sp+168)+1)>>8);
    const RelativeMotion relative{m,f.cpu,normal,ground};
    if (!relative.approaching()) {
        f.cpu.r2 = 0;
        return;
    }

    // A half turn about the line of centers preserves the normal component
    // and negates the tangent component of the relative velocity.
    f.cpu.r7 = extend(relative.normal[0]);
    f.call(rotate,normal,2048,basis);
    f.call(transform,basis,reflected,reflected);
    uint32_t reflected_x = 0;
    for (unsigned i=0; i<12; i+=4) {
        if (ground && i==4) { m.put32(output+i,0); continue; }
        const auto vb = m.u32(b+i);
        const auto va = m.u32(a+i);
        const auto change = m.u32(reflected+i);
        if (!i) reflected_x = change;
        m.put32(output+i,weighted(va+change,vb,weight));
    }
    for (unsigned i=0; i<12; i+=4) {
        if (ground && i==4) { m.put32(a+i,0); continue; }
        const auto va = m.u32(a+i);
        const auto vb = m.u32(b+i);
        const auto change = i ? m.u32(reflected+i) : reflected_x;
        m.put32(a+i,weighted(va,vb-change,weight));
    }
    const auto result = Point::read(m,output);
    result.write(m,b);
    f.cpu.r3 = extend(result.y);
    f.cpu.r2 = 1;
}
} // namespace

void heading_integer(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,16,8};
    const int32_t x0 = int32_t(ctx->r4), y0 = int32_t(ctx->r5);
    const int32_t x1 = int32_t(ctx->r6), y1 = int32_t(ctx->r7);
    int32_t dx = int32_t(uint32_t(x1)-uint32_t(x0));
    int32_t dy = int32_t(uint32_t(y1)-uint32_t(y0));
    // Preserve the slope while reducing both differences to signed halves.
    while (dx<-32768 || dx>32767 || dy<-32768 || dy>32767) {
        dx >>= 1;
        dy >>= 1;
    }
    const int32_t xx = dx*dx, yy = dy*dy;
    const auto distance = int32_t(distance_from_squared(f,float(yy)+float(xx)));
    ctx->f0.u32l = uint32_t(distance);
    ctx->r5 = extend(uint32_t(distance));
    if (!distance) { return_heading(*ctx,0); return; }
    const bool vertical = xx<yy;
    finish_heading(f,x0,y0,x1,y1,vertical,((vertical ? dx : dy)*4096)/distance);
}

void heading_float(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,80,16,2};
    // Save full pairs, including each preserved register's odd half.
    const std::array saved{&ctx->f20,&ctx->f22,&ctx->f24,&ctx->f26,&ctx->f28,&ctx->f30};
    for (unsigned i=0; i<saved.size(); ++i)
        scooby_memory_write(ram,extend(f.sp+32+8*i),8,saved[i]->u64,__func__);
    const float x0 = ctx->f12.fl, y0 = ctx->f14.fl;
    const float x1 = std::bit_cast<float>(uint32_t(ctx->r6));
    const float y1 = std::bit_cast<float>(uint32_t(ctx->r7));
    const float dx = x1-x0, dy = y1-y0;
    const float xx = dx*dx, yy = dy*dy;
    const auto distance = distance_from_squared(f,yy+xx);
    ctx->f0.fl = 0.001f;
    if (ctx->f0.fl<distance) {
        const bool vertical = xx<yy;
        ctx->f0.fl = ((vertical ? dx : dy)/distance)*4096.0f;
        finish_heading(f,x0,y0,x1,y1,vertical,int32_t(ctx->f0.fl));
    } else return_heading(*ctx,0);
    // Paired loads are two word reads on this host. Preserve both polls.
    for (unsigned i=0; i<saved.size(); ++i) {
        const auto slot = f.sp+32+8*i;
        const auto high = f.mem.u32(slot);
        saved[i]->u64 = (uint64_t(high)<<32)|f.mem.u32(slot+4);
    }
}

void heading_difference(uint8_t*, recomp_context* ctx) {
    const int from = int(ctx->r4&4095), to = int(ctx->r5&4095);
    int difference = to-from;
    if (difference>2048) difference -= 4096;
    else if (difference< -2048) difference += 4096;
    ctx->r2 = extend(uint32_t(difference));
    ctx->r3 = uint32_t(std::abs(difference));
}

void rotation_about_axis(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,136,112,5};
    const auto m = f.mem;
    const Address axis = uint32_t(ctx->r4), out = uint32_t(ctx->r6);
    const auto angle = signed_half(uint32_t(ctx->r5));
    const Address angles = f.sp+16, flat = f.sp+32, basis = f.sp+48;
    m.put32(angles,0);
    m.put32(angles+4,0);
    const auto x = m.u32(axis);
    const auto roll = signed_half(0u-f.call(heading,0,0,x,m.u32(axis+4)));
    m.put32(angles+8,roll);
    f.call(euler,angles,basis);
    f.call(transform,basis,axis,flat);
    const auto z = m.u32(flat+8);
    const auto yaw = 0u-signed_half(f.call(heading,0,0,z,m.u32(flat)));
    m.put32(angles+4,yaw);
    m.put32(angles+8,roll);
    m.put32(angles,0);
    f.call(euler,angles,basis);
    m.put32(angles+4,0);
    m.put32(angles+8,angle);
    m.put32(angles,0);
    f.call(euler,angles,out);
    f.call(relative_basis,basis,out,out);
    f.call(multiply,out,basis,out);
}

void contact_resolve_motion(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,152,128,4};
    resolve_motion(f,false);
}
void contact_resolve_ground_motion(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,152,128,4};
    resolve_motion(f,true);
}
void contact_is_approaching(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const RelativeMotion relative{m,*ctx,uint32_t(ctx->r29)-32,false};
    ctx->r2 = relative.approaching();
}
void node_reset_pose(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    Address nodes = uint32_t(ctx->r4);
    const uint32_t count = uint32_t(ctx->r5);
    for (unsigned i=0; i<count; ++i,nodes+=4) {
        for (unsigned axis=0; axis<12; axis+=4) m.put32(m.u32(nodes)+0x6c+axis,0);
        for (unsigned axis=0; axis<12; axis+=4) m.put32(m.u32(nodes)+0x60+axis,0);
        for (unsigned axis=0; axis<12; axis+=4) m.put32(m.u32(nodes)+0x78+axis,4096);
    }
    if (count) ctx->r2 = 0;
    ctx->r3 = extend(count);
}
} // namespace recovered
