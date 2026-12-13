#include "collision.hpp"

namespace recovered {
using namespace collision;

namespace {
constexpr uint32_t enabled = 0x10;
constexpr uint32_t inactive = 0x40;

struct Output {
    Address valid, first, second, motion_a, motion_b;
};

void test_pair(Frame& f, Address owner, Address left, Address right, Output out) {
    f.mem.put32(f.sp+16,out.first);
    f.mem.put32(f.sp+20,out.second);
    f.mem.put32(f.sp+24,out.motion_a);
    f.mem.put32(f.sp+28,out.motion_b);
    f.call(contact,owner+0x18,left,right,out.valid);
}

bool participates(Memory m, Address node) {
    const auto model = m.u32(node+Node::model);
    return m.u32(model+0x28) && (m.u32(node+Node::flags)&enabled);
}

void test_objects(Frame& f, Output out, bool clear_motion) {
    const auto m = f.mem;
    const Address owner = uint32_t(f.cpu.r4), other = uint32_t(f.cpu.r5);
    const bool skip = m.u32(owner+inactive)!=0;
    m.put32(out.valid,0);
    if (!skip && !m.u32(other+inactive)) {
        f.call(update_motion,owner);
        f.call(update_motion,other);
        if (clear_motion) {
            Point{}.write(m,out.motion_a);
            Point{}.write(m,out.motion_b);
        }
        for (Address a=m.u32(owner+Object::last_node); a; a=m.u32(a+Node::older)) {
            if (!participates(m,a)) continue;
            for (Address b=m.u32(other+Object::last_node); b; b=m.u32(b+Node::older)) {
                if (participates(m,b)) test_pair(f,owner,a,b,out);
            }
        }
    }
    f.cpu.r2 = extend(m.u32(out.valid));
}

struct Shape {
    Address model, state;
    bool box;

    Address motion() const { return state+(box ? 64 : 12); }
    Address size() const { return model+12; }
    Shape next() const { return {model+(box ? 88 : 16),state+(box ? 76 : 24),box}; }
};

void integer_center(Memory m, Address box, Address dst) {
    for (unsigned i=0; i<12; i+=4)
        m.put32(dst+i,uint32_t(m.s32(box+48+i)/4096));
}

void predict_center(Frame& f, Shape moving, Address dst) {
    // Spheres store whole coordinates and Q12 motion. Boxes store both
    // values in Q12 and add before truncating towards zero.
    const auto m = f.mem;
    for (unsigned i=0; i<12; i+=4) {
        if (moving.box) {
            const auto position = m.u32(moving.state+48+i);
            const auto delta = m.u32(moving.motion()+i);
            f.cpu.r3 = extend(position);
            m.put32(dst+i,uint32_t(int32_t(position+delta)/4096));
        } else {
            const auto delta = uint32_t(m.s32(moving.motion()+i)/4096);
            f.cpu.r3 = extend(delta);
            m.put32(dst+i,m.u32(moving.state+i)+delta);
        }
    }
}

// This adapter keeps transient points, motion outputs and outgoing stack
// arguments in the guest frame. The actual pairing is shape-independent:
// test the predicted center, measure the nearest point from the current
// center, and copy both motion vectors only if the result improved.
struct NodeContacts {
    Frame& f;
    Address valid;
    Address current, target, predicted;
    Address source_slot, target_slot, remaining;
    Address output_args;

    explicit NodeContacts(Frame& frame)
        : f(frame), valid(uint32_t(f.cpu.r7)), current(f.sp+32), target(f.sp+48),
          predicted(f.sp+64), source_slot(f.sp+84), target_slot(f.sp+92),
          remaining(f.sp+100), output_args(f.sp+176) {}

    Address target_pointer(bool box) const { return f.sp+(box ? 116 : 108); }

    bool intersects(Shape a, Shape b) {
        const auto m = f.mem;
        if (b.box) {
            integer_center(m,b.state,target);
            const Address center = m.u32(target_pointer(a.box));
            if (a.box) {
                m.put32(f.sp+16,a.state);
                m.put32(f.sp+20,b.state);
                return f.call(test_boxes,predicted,center,a.size(),b.size())!=0;
            }
            m.put32(f.sp+16,b.state);
            return f.call(test_sphere_box,predicted,center,m.u32(a.size()),b.size())!=0;
        }
        if (a.box) {
            m.put32(f.sp+16,a.state);
            return f.call(test_sphere_box,b.state,predicted,m.u32(b.size()),a.size())!=0;
        }
        const uint32_t first_radius = m.u32(a.size());
        return f.call(test_spheres,predicted,b.state,first_radius,m.u32(b.size()))!=0;
    }

    bool improves_contact(Shape a, Shape b) {
        const auto m = f.mem;
        if (a.box) integer_center(m,a.state,current);
        const Address query = a.box ? current : a.state;
        if (b.box) {
            const Address center = m.u32(target_pointer(a.box));
            m.put32(f.sp+20,m.u32(output_args));
            m.put32(f.sp+16,valid);
            m.put32(f.sp+24,m.u32(output_args+4));
            return f.call(closest_box,query,center,b.size(),b.state)!=0;
        }
        m.put32(f.sp+16,m.u32(output_args));
        m.put32(f.sp+20,m.u32(output_args+4));
        return f.call(closest_sphere,query,b.state,m.u32(b.size()),valid)!=0;
    }

    void save_motion(Shape shape, unsigned offset) {
        const auto dst = f.mem.u32(output_args+offset);
        const auto motion = Point::read(f.mem,shape.motion());
        motion.write(f.mem,dst);
        f.cpu.r3 = extend(motion.y);
    }

    void against(Shape source, bool boxes) {
        const auto m = f.mem;
        const Address node = m.u32(target_slot);
        const Address model = m.u32(node+Node::model);
        const unsigned count = m.u16(model+(boxes ? 0x2a : 0x28));
        if (!count) return;
        const Address records = m.u32(model+(boxes ? 0x14 : 0x10));
        const Address state = m.u32(node+(boxes ? 0xd8 : 0xd4));
        Shape candidate{records,state,boxes};
        for (unsigned i=0; i<count; ++i,candidate=candidate.next()) {
            if (intersects(source,candidate) && improves_contact(source,candidate)) {
                save_motion(source,8);
                save_motion(candidate,12);
            }
        }
    }

    void scan(Shape source) {
        const auto m = f.mem;
        m.put32(target_pointer(source.box),target);
        for (;;) {
            predict_center(f,source,predicted);
            against(source,false);
            against(source,true);
            const auto left = m.u32(remaining)-1;
            m.put32(remaining,left);
            if (!left || m.u32(valid)) break;
            source = source.next();
        }
    }

    uint32_t resolve() {
        const auto m = f.mem;
        const Address first = uint32_t(f.cpu.r5);
        m.put32(source_slot,first);
        m.put32(target_slot,uint32_t(f.cpu.r6));
        const Address model = m.u32(first+Node::model);
        f.cpu.r3 = extend(model);
        const auto spheres = m.u16(model+0x28);
        m.put32(remaining,spheres);
        if (spheres) {
            const bool done = m.u32(valid)!=0;
            const auto buffer = m.u32(first+0xd4);
            const auto records = m.u32(model+0x10);
            if (!done) scan({records,buffer,false});
        }

        const Address box_model = m.u32(m.u32(source_slot)+Node::model);
        const auto boxes = m.u16(box_model+0x2a);
        m.put32(remaining,boxes);
        if (boxes) {
            const auto node = m.u32(source_slot);
            const auto found = m.u32(valid);
            const auto records = m.u32(box_model+0x14);
            const auto buffer = m.u32(node+0xd8);
            if (found) return found;
            scan({records,buffer,true});
        }
        return m.u32(valid);
    }
};
} // namespace

void contact_test_nodes(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,160,120,9};
    ctx->r2 = extend(NodeContacts(f).resolve());
}

void contact_test_objects(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,112,72,8};
    test_objects(f,{f.sp+64,uint32_t(ctx->r6),uint32_t(ctx->r7),f.sp+32,f.sp+48},false);
}

void contact_test_objects_moving(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,80,40,8};
    test_objects(f,{f.sp+32,uint32_t(ctx->r6),uint32_t(ctx->r7),
                    f.mem.u32(f.sp+96),f.mem.u32(f.sp+100)},true);
}

void contact_test_object_node(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,104,72,7};
    const auto m = f.mem;
    const Address owner = uint32_t(ctx->r4), fixed = uint32_t(ctx->r5);
    const Output out{f.sp+64,uint32_t(ctx->r6),uint32_t(ctx->r7),f.sp+32,f.sp+48};
    const bool skip = m.u32(owner+inactive)!=0;
    m.put32(out.valid,0);
    if (!skip && !m.u32(m.u32(fixed+Node::owner)+inactive) &&
        (m.u32(fixed+Node::flags)&enabled)) {
        f.call(update_motion,owner);
        f.call(update_motion,m.u32(fixed+Node::owner));
        for (Address node=m.u32(owner+Object::last_node); node; node=m.u32(node+Node::older)) {
            if (m.u32(node+Node::flags)&enabled) test_pair(f,owner,node,fixed,out);
        }
    }
    ctx->r2 = extend(m.u32(out.valid));
}
} // namespace recovered
