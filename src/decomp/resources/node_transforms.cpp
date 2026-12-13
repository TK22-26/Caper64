#include "scene.hpp"
#include <algorithm>

namespace recovered {
using namespace scene;

namespace {
constexpr Address make_scale = revision(0x80059560,0x800595B0);
constexpr Address make_basis = revision(0x80058F10,0x80058F60);
constexpr Address multiply_basis = revision(0x80058620,0x80058670);
constexpr Address transform_raw = revision(0x80057A90,0x80057AE0);
constexpr Address transform_q12_entry = revision(0x800577F0,0x80057840);
constexpr Address transform_wide = revision(0x80057930,0x80057980);
constexpr Address pack = revision(0x80057CF0,0x80057D40);
constexpr Address length3 = revision(0x80056CF4,0x80056D44);
constexpr Address build_nodes = revision(0x8005B560,0x8005B5B0);
constexpr Address build_object = revision(0x8005B6D8,0x8005B728);
constexpr Address allocate_buffers = revision(0x8005AA24,0x8005AA74);
constexpr Address clear_motion = revision(0x8005B764,0x8005B7B4);
constexpr Address update_motion = revision(0x8005B870,0x8005B8C0);
constexpr Address expand_radius = revision(0x8005BB28,0x8005BB78);
constexpr uint32_t basis = 0x94, translation = 0xc4;
constexpr uint32_t basis_ready = 0x44, motion_ready = 0x48, radius = 0x3c;

struct MotionLayout {
    uint32_t source_offset, count_offset, buffer_offset;
    uint32_t source_size, element_size, position, delta;
};
constexpr MotionLayout points{0x10,0x28,0xd4,16,24,0,12};
constexpr MotionLayout frames{0x14,0x2a,0xd8,88,76,48,64};

struct Vec3 {
    uint32_t x,y,z;
    static Vec3 load(Memory m, Address p) { return {m.u32(p),m.u32(p+4),m.u32(p+8)}; }
    void store(Memory m, Address p) const {
        m.put32(p,x);
        m.put32(p+4,y);
        m.put32(p+8,z);
    }
};

uint32_t local_coordinate(Memory m, Address node, unsigned offset) {
    const Address model = m.u32(node+Node::model);
    return m.u32(node+0x60+offset)+m.u32(model+0x18+offset);
}

void apply_translation(Memory m, Address dst, Address from, bool integer, recomp_context& cpu) {
    for (unsigned i=0; i<12; i+=4) {
        const uint32_t amount = integer ? uint32_t(m.s32(from+i)/4096) : m.u32(from+i);
        const auto value = m.u32(dst+i)+amount;
        m.put32(dst+i,value);
        cpu.r2 = extend(value);
        cpu.r3 = extend(amount);
    }
}

unsigned buffer_count(Memory m, Address node, MotionLayout layout) {
    return m.u16(m.u32(node+Node::model)+layout.count_offset);
}

void reset_buffer(Memory m, Address node, MotionLayout layout, recomp_context& cpu) {
    const Address buffer = m.u32(node+layout.buffer_offset);
    cpu.r3 = extend(buffer);
    if (!buffer) return;
    cpu.r2 = 0;
    for (unsigned i=0; i<buffer_count(m,node,layout); ++i) {
        const Address delta = buffer+layout.element_size*i+layout.delta;
        Vec3{}.store(m,delta);
        cpu.r3 = extend(delta+8+layout.element_size);
    }
}

void advance_points(Frame& f, Address node) {
    const auto m = f.mem;
    Address point = m.u32(node+points.buffer_offset);
    if (!point) return;
    const Address model = m.u32(node+Node::model);
    unsigned count = m.u16(model+points.count_offset);
    Address source = m.u32(model+points.source_offset);
    f.cpu.r2 = extend(model);
    f.cpu.r3 = count;
    for (unsigned i=0; i<count; ++i) {
        const Address delta = point+points.delta;
        Vec3::load(m,point).store(m,delta);
        f.call(transform_q12_entry,node+basis,source,point);
        apply_translation(m,point,node+translation,true,f.cpu);
        const Vec3 current = Vec3::load(m,point);
        const Vec3 previous = Vec3::load(m,delta);
        const Vec3 motion{(current.x-previous.x)<<12,(current.y-previous.y)<<12,
                          (current.z-previous.z)<<12};
        motion.store(m,delta);
        f.cpu.r2 = 0;
        f.cpu.r3 = extend(motion.x);
        f.cpu.r5 = extend(previous.z);
        source += points.source_size;
        point += points.element_size;
        count = buffer_count(m,node,points);
    }
}

void advance_frames(Frame& f, Address node) {
    const auto m = f.mem;
    Address frame = m.u32(node+frames.buffer_offset);
    if (!frame) return;
    const Address model = m.u32(node+Node::model);
    unsigned count = m.u16(model+frames.count_offset);
    Address source = m.u32(model+frames.source_offset);
    f.cpu.r2 = extend(model);
    f.cpu.r3 = count;
    for (unsigned i=0; i<count; ++i) {
        const Address position = frame+frames.position, delta = frame+frames.delta;
        const Vec3 old = Vec3::load(m,position);
        old.store(m,delta);
        f.cpu.r7 = extend(old.z);
        f.call(transform_raw,node+basis,source,position);
        apply_translation(m,position,node+translation,false,f.cpu);
        f.call(multiply_basis,node+basis,source+0x18,frame);
        const Vec3 current = Vec3::load(m,position);
        const Vec3 previous = Vec3::load(m,delta);
        const Vec3 motion{current.x-previous.x,current.y-previous.y,current.z-previous.z};
        motion.store(m,delta);
        f.cpu.r2 = 0;
        f.cpu.r3 = extend(motion.y);
        f.cpu.r5 = extend(previous.x);
        f.cpu.r6 = extend(previous.y);
        f.cpu.r7 = extend(previous.z);
        source += frames.source_size;
        frame += frames.element_size;
        count = buffer_count(m,node,frames);
    }
}

void visit_motion_buffers(Frame& f, Address owner, bool reset) {
    const auto m = f.mem;
    f.cpu.r17=extend(owner);
    f.cpu.r2 = extend(m.u32(owner+basis_ready));
    if (!f.cpu.r2) f.call(build_object,owner);
    if (!reset) {
        f.cpu.r2 = extend(m.u32(owner+motion_ready));
        if (f.cpu.r2) return;
    }
    for (Address node=m.u32(owner+Object::last_node); node; node=m.u32(node+Node::older)) {
        const Address model = m.u32(node+Node::model);
        // Both halfword counts occupy a single word in the model.
        f.cpu.r2 = extend(m.u32(model+points.count_offset));
        if (!f.cpu.r2) continue;
        f.cpu.r16=extend(node);
        const bool fresh = f.call(allocate_buffers,node)!=0;
        // Seed a new buffer with the current position before measuring
        // displacement, so that the first visible delta is zero.
        if (fresh && !reset) f.call(update_motion,node);
        f.call(reset ? clear_motion : update_motion,node);
    }
    if (!reset) f.cpu.r2 = 1;
    m.put32(owner+motion_ready,reset ? 0 : 1);
}
} // namespace

void node_build_transforms(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,120,96,5};
    const auto m = f.mem;
    const Address head = uint32_t(ctx->r4), parent = uint32_t(ctx->r5);
    const Address inherited_scale = uint32_t(ctx->r6), scale = f.sp+32, point = f.sp+16;
    // The order is significant. All siblings build local bases first,
    // then compose world transforms, then recurse using shared scratch.
    for (auto node=head; node; node=m.u32(node+Node::sibling)) {
        f.call(make_scale,node+Node::scale,scale);
        f.call(make_basis,node+0x6c,node+Node::scale,node+basis);
    }
    for (auto node=head; node; node=m.u32(node+Node::sibling)) {
        if (m.u32(node+Node::flags)&7) f.call(multiply_basis,node+basis,inherited_scale,node+basis);
        else f.call(multiply_basis,parent,node+basis,node+basis);
        for (unsigned i=0; i<12; i+=4) m.put32(point+i,local_coordinate(m,node,i));
        f.call(transform_raw,parent,point,node+translation);
        apply_translation(m,node+translation,parent+0x30,false,*ctx);
        f.call(pack,node+basis,node);
    }
    for (auto node=head; node; node=m.u32(node+Node::sibling)) {
        const Address child = m.u32(node+Node::child);
        if (child) {
            f.live(Node::scale,node,parent,inherited_scale,head);
            f.call(build_nodes,child,node+basis,scale);
        }
    }
}

void object_build_transforms(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,160,144,2};
    const Address owner = uint32_t(ctx->r4), scale = f.sp+16, transform = f.sp+80;
    f.call(make_scale,owner+Object::scale,scale);
    f.call(make_basis,owner+0x24,owner+Object::scale,transform);
    for (unsigned i=0; i<12; i+=4) f.mem.put32(transform+0x30+i,f.mem.u32(owner+12+i)<<12);
    f.live(owner,transform);
    f.call(build_nodes,f.mem.u32(owner+Object::root),transform,scale);
    ctx->r2 = 1;
    f.mem.put32(owner+basis_ready,1);
    f.mem.put32(owner+motion_ready,0);
}

void node_clear_motion(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    reset_buffer(m,uint32_t(ctx->r4),points,*ctx);
    reset_buffer(m,uint32_t(ctx->r4),frames,*ctx);
}

void object_clear_motion(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    visit_motion_buffers(f,uint32_t(ctx->r4),true);
}

void node_update_motion(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,64,32,6};
    const Address node = uint32_t(ctx->r4);
    advance_points(f,node);
    advance_frames(f,node);
}

void object_update_motion(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    visit_motion_buffers(f,uint32_t(ctx->r4),false);
}

void node_expand_radius(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,48,32,3};
    const auto m = f.mem;
    const Address output = uint32_t(ctx->r6);
    const uint32_t inherited = uint32_t(ctx->r5);
    for (Address node=uint32_t(ctx->r4); node; node=m.u32(node+Node::sibling)) {
        const Address position = f.sp+16;
        const Vec3 offset{local_coordinate(m,node,0),local_coordinate(m,node,4),
                          local_coordinate(m,node,8)};
        offset.store(m,position);
        ctx->r3 = extend(offset.z);
        uint32_t distance = inherited;
        if (offset.x || offset.y || offset.z)
            distance += f.call(length3,position,offset.y);
        const Address model = m.u32(node+Node::model);
        const uint32_t edge = distance+m.u32(model+0x2c);
        const bool larger = m.u32(output)<edge;
        if (larger) m.put32(output,edge);
        ctx->r3 = extend(edge);
        ctx->r2 = larger;
        if (const Address child = m.u32(node+Node::child))
            f.call(expand_radius,child,distance,output);
    }
}

void object_compute_radius(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const auto m = f.mem;
    const Address owner = uint32_t(ctx->r4);
    const Address root = m.u32(owner+Object::root);
    m.put32(owner+radius,0);
    f.call(expand_radius,root,0,owner+radius);
    const Address scale = owner+Object::scale;
    const int32_t largest = std::max({m.s32(scale+4),m.s32(scale),m.s32(scale+8)});
    // The multiply retains the low 32 bits before the logical Q12 shift.
    const uint32_t scaled = (m.u32(owner+radius)*uint32_t(largest))>>12;
    m.put32(owner+radius,scaled);
    ctx->r2 = scaled;
    ctx->r3 = extend(uint32_t(largest));
}

void node_transform_point(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,3};
    const Address node = uint32_t(ctx->r4), src = uint32_t(ctx->r5), dst = uint32_t(ctx->r6);
    const Address owner = f.mem.u32(node+Node::owner);
    if (!f.mem.u32(owner+basis_ready)) f.call(build_object,owner);
    f.call(transform_wide,node+basis,src,dst);
    apply_translation(f.mem,dst,node+translation,true,*ctx);
}
} // namespace recovered
