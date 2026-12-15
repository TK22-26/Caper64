#include "graphics.hpp"
#include "frame_events.hpp"

namespace recovered {
using namespace graphics;

namespace {
constexpr Address build_world = revision(0x8005B6D8,0x8005B728);
constexpr Address pack_node = revision(0x80057C10,0x80057C60);
constexpr Address draw_list = revision(0x80061040,0x80061090);
constexpr Address begin_bounds = revision(0x8005A778,0x8005A7C8);
constexpr Address draw_bounds = revision(0x8005A68C,0x8005A6DC);
constexpr Address update_motion = revision(0x8005BA94,0x8005BAE4);
constexpr Address show_bounds = revision(0x8008FEA0,0x8008FF00);
constexpr Address red = revision(0x800C1570,0x800C15D0);
constexpr Address green = revision(0x800BAF8C,0x800BAFEC);
constexpr Address blue = revision(0x800BB051,0x800BB0B1);
constexpr uint32_t env_color = 0xfb000000;
constexpr uint32_t full = 4096;
constexpr uint32_t visible = 16;

struct Scene {
    Frame& f;
    Memory m;
    Address facing_matrices = 0;
    uint32_t total = 0;
    bool collect = false;

    void prepare_view() {
        collect = caper::timing::begin_view();
        const Address local = f.sp+16;
        copy_matrix(m,view,local);
        const Address first = m.u32(matrix_cursor);
        for (unsigned i=0; i<12; i+=4) m.put32(local+48+i,0);
        f.call(pack_affine,local,first,view+64,local+64);
        const Address packed = m.u32(matrix_cursor);
        DisplayList list{m};
        list.emit(0xda380005,packed-0x80000000u);
        facing_matrices = packed+64;
        m.put32(matrix_cursor,facing_matrices);
        for (unsigned i=0; i<8; ++i) {
            f.call(pack_affine,facing+64*i,m.u32(matrix_cursor));
            m.put32(matrix_cursor,m.u32(matrix_cursor)+64);
        }
    }

    Address prepare_nodes(Address object) {
        if (!m.u32(object+0x44)) f.call(build_world,object);
        const Address relative = f.sp+80;
        const Address head = m.u32(object+Object::last_node);
        for (Address node=head; node; node=m.u32(node+Node::older)) {
            for (unsigned i=0; i<12; i+=4) {
                const uint32_t pos = m.u32(node+0xc4+i);
                m.put32(relative+i,pos-m.u32(eye+i));
            }
            const Address output = m.u32(matrix_cursor);
            m.put32(node+0x40,output);
            const Address packed = m.u32(node+0x40);
            m.put32(matrix_cursor,output+64);
            f.cpu.r3 = extend(output+64);
            f.call(pack_node,relative,node,packed);
            if(collect) caper::timing::bind({packed,object,node});
        }
        return head ? m.u32(object+Object::last_node) : 0;
    }

    void begin_object(Address object) {
        const uint32_t brightness = m.u32(object+0xa0);
        f.cpu.r7 = extend(brightness);
        if (brightness==full) return;
        const auto r = (uint32_t(m.u8(red))*brightness)>>12;
        const auto g = (uint32_t(m.u8(green))*brightness)>>12;
        DisplayList list{m};
        const auto b = (uint32_t(m.u8(blue))*brightness)>>12;
        const uint32_t color = (r<<24)|((g&255)<<16)|((b&255)<<8)|255;
        f.cpu.r3 = extend(color);
        f.cpu.r4 = (b&255)<<8;
        f.cpu.r5 = extend(list.cursor);
        f.cpu.r6 = r;
        list.emit(env_color,color);
        list.sync();
    }

    void end_object(Address object) {
        if (m.u32(object+0xa0)==full) return;
        DisplayList list{m};
        const auto r = uint32_t(m.u8(red));
        const auto b = uint32_t(m.u8(blue));
        const auto g = uint32_t(m.u8(green));
        const uint32_t color = (r<<24)|(g<<16)|(b<<8)|255;
        f.cpu.r3 = extend(color);
        f.cpu.r4 = b<<8;
        f.cpu.r5 = extend(list.cursor);
        list.emit(env_color,color);
    }

    void draw_node(Address node, unsigned slot) {
        if (!(m.u32(node+Node::flags)&visible)) return;
        if (!m.u32(m.u32(node+Node::model)+4*slot)) return;
        DisplayList list{m};
        list.matrix(m.u32(node+0x40),true);
        const unsigned billboard = m.u32(node+Node::flags)&7;
        f.cpu.r3 = billboard;
        if (billboard) list.matrix(facing_matrices+64*billboard,false);

        const Address data = m.u32(m.u32(node+Node::model)+4*slot);
        total += m.u32(data);
        // Later passes spill and restore both constants across this call.
        if (slot!=2) {
            m.put32(f.sp+96,env_color);
            m.put32(f.sp+100,full);
        }
        f.call(draw_list,node,data+8);
        if (slot!=2) {
            f.cpu.r9 = extend(m.u32(f.sp+100));
            f.cpu.r8 = extend(m.u32(f.sp+96));
        }
    }

    void draw_pass(unsigned slot, bool descending) {
        if (slot==2) f.cpu.r16=extend(facing+8*64);
        for (unsigned i=0; i<48; ++i) {
            const unsigned bucket = descending ? 47-i : i;
            Address item = m.u32(bucket_heads+4*bucket);
            while (item) {
                f.live(f.cpu.r16,item,slot==2 ? eye : bucket_heads+4*bucket,
                       bucket,total,facing_matrices,slot==2 ? 0xda380001 : 0x80000000,
                       slot==2 ? 0x80000000 : 0xda380001,0xda380003);
                begin_object(item);
                const Address head = slot==2 ? prepare_nodes(item) : m.u32(item+Object::last_node);
                for (Address node=head; node; node=m.u32(node+Node::older))
                    draw_node(node,slot);
                f.cpu.r16=0;
                end_object(item);
                item = m.u32(item+0x88);
            }
        }
    }

    void draw_enclosures() {
        f.call(begin_bounds);
        for (unsigned i=0; i<48; ++i) {
            Address item = m.u32(bucket_heads+4*i);
            while (item) {
                f.live(0,item,bucket_heads+4*i,i,total,facing_matrices);
                f.call(update_motion,item);
                for (Address node=m.u32(item+Object::last_node); node; node=m.u32(node+Node::older))
                    if (m.u32(node+Node::flags)&visible) {
                        f.cpu.r16=extend(node);
                        f.call(draw_bounds,node);
                    }
                item = m.u32(item+0x88);
            }
        }
    }
};
} // namespace

void draw_sorted_objects(uint8_t* ram, CpuContext* ctx) {
    Frame f{ram,ctx,__func__,144,104,9};
    Scene scene{f,f.mem};
    scene.prepare_view();

    // The first and last model slots below use reverse depth order. The
    // middle passes and optional bounds display walk from near to far.
    DisplayList background{f.mem};
    ctx->r3 = extend(background.cursor);
    ctx->r4 = extend(0xd9fffffe);
    background.emit(0xd9fffffe,0);
    background.sync();
    scene.draw_pass(2,true);

    DisplayList foreground{f.mem};
    ctx->r3 = extend(foreground.cursor);
    ctx->r4 = extend(0xd9ffffff);
    foreground.emit(0xd9ffffff,1);
    scene.draw_pass(0,false);
    if (f.mem.u32(show_bounds)) scene.draw_enclosures();
    scene.draw_pass(1,false);
    scene.draw_pass(3,true);
    ctx->r2 = extend(scene.total);
}
} // namespace recovered
