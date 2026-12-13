#include "graphics.hpp"

namespace recovered {
using namespace graphics;

namespace {
struct Color { uint32_t red, green, blue; };

void vertex(Memory m, Address at, unsigned index, uint32_t x, uint32_t y, uint32_t z, Color color) {
    // The three index bits choose right, bottom and back, respectively.
    m.put16(at,uint16_t(index&1 ? x : 0u-x));
    m.put16(at+2,uint16_t(index&2 ? 0u-y : y));
    m.put16(at+4,uint16_t(index&4 ? 0u-z : z));
    m.put16(at+6,0);
    m.put16(at+8,0);
    m.put16(at+10,0);
    m.put8(at+12,uint8_t(color.red));
    m.put8(m.u32(vertex_cursor)+13,uint8_t(color.green));
    m.put8(m.u32(vertex_cursor)+14,uint8_t(color.blue));
    m.put8(m.u32(vertex_cursor)+15,255);
    m.put32(vertex_cursor,m.u32(vertex_cursor)+16);
}

void draw_bounds(Frame& f, Address vertices) {
    DisplayList list{f.mem};
    const Address start = list.cursor;
    const Address matrix = f.mem.u32(matrix_cursor);
    list.matrix(matrix,true);
    f.mem.put32(matrix_cursor,matrix+64);
    list.sync();
    list.emit(0x01008010,vertices); // load eight packed vertices
    constexpr unsigned faces[][3]{
        {3,1,0},{3,0,2}, {4,5,7},{6,4,7}, {0,1,5},{0,5,4},
        {7,3,2},{7,2,6}, {1,3,7},{1,7,5}, {0,4,6},{0,6,2}
    };
    for (auto& face : faces) {
        const auto triangle = 0x05000000 | (face[0]<<17) | (face[1]<<9) | (face[2]<<1);
        list.emit(triangle,0);
    }
    list.sync();
    f.cpu.r4=extend(0xe7000000);
    f.cpu.r5=extend(0xda380003);
    f.cpu.r6=extend(0x01008010);
    f.cpu.r7=extend(0x05060200);
    f.cpu.r2 = extend(list.cursor);
    f.cpu.r3 = extend(start);
}
} // namespace

void draw_sphere_enclosure(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,104,80,4};
    const auto m = f.mem;
    const Address center = uint32_t(ctx->r4), matrix = f.sp+16;
    const uint32_t radius = uint32_t(ctx->r5);
    const Address vertices = m.u32(vertex_cursor);
    const Color base{uint32_t(ctx->r6),uint32_t(ctx->r7),m.u32(f.sp+120)};
    for (unsigned i=0; i<8; ++i) {
        const Color color{base.red+16*i,base.green,base.blue+32*i};
        vertex(m,vertices+i*16,i,radius,radius,radius,color);
    }
    f.call(identity,matrix);
    for (unsigned i=0; i<12; i+=4) {
        const uint32_t position = m.u32(center+i)<<12;
        const uint32_t origin = m.u32(eye+i);
        m.put32(matrix+48+i,position-origin);
        ctx->r3 = extend(origin);
    }
    f.call(pack_affine,matrix,m.u32(matrix_cursor));
    draw_bounds(f,vertices);
}

void draw_box_enclosure(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,104,80,4};
    const auto m = f.mem;
    const Address extents = uint32_t(ctx->r4), state = uint32_t(ctx->r5);
    const Address vertices = m.u32(vertex_cursor), matrix = f.sp+16;
    constexpr Color colors[]{
        {192,0,0},{192,192,0},{192,192,0},{0,192,0},
        {0,0,192},{0,0,192},{0,0,192},{0,0,192}
    };
    for (unsigned i=0; i<8; ++i) {
        const auto x = m.u32(extents);
        const auto y = m.u32(extents+4);
        const auto z = m.u32(extents+8);
        vertex(m,vertices+i*16,i,x,y,z,colors[i]);
    }
    copy_matrix(m,state,matrix);
    std::array<uint32_t,3> origin;
    for (unsigned i=0; i<3; ++i) {
        const uint32_t position = m.u32(matrix+48+4*i);
        origin[i] = m.u32(eye+4*i);
        m.put32(matrix+48+4*i,position-origin[i]);
    }
    f.call(pack_affine,matrix,m.u32(matrix_cursor),origin[0],origin[1]);
    draw_bounds(f,vertices);
}

void draw_node_enclosures(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,72,40,6};
    const auto m = f.mem;
    const Address node = uint32_t(ctx->r4);
    const Address sphere_model = m.u32(node+Node::model);
    const unsigned spheres = m.u16(sphere_model+0x28);
    ctx->r2 = extend(sphere_model);
    if (spheres) {
        Address model = m.u32(sphere_model+0x10);
        Address state = m.u32(node+0xd4);
        for (unsigned i=0; i<spheres; ++i) {
            m.put32(f.sp+16,128);
            f.live(i+1,state+24,model+16,spheres,node,128);
            f.call(draw_sphere_bounds,state,m.u32(model+12),128,128);
            model+=16;
            state+=24;
        }
        ctx->r2 = 0;
    }
    const Address box_model = m.u32(node+Node::model);
    const unsigned boxes = m.u16(box_model+0x2a);
    if (boxes) {
        Address model = m.u32(box_model+0x14);
        Address state = m.u32(node+0xd8);
        for (unsigned i=0; i<boxes; ++i) {
            m.put32(f.sp+16,64);
            f.live(i,state,model,boxes,64);
            f.call(draw_box_bounds,model+12,state,64,64);
            model+=88;
            state+=76;
        }
        ctx->r2 = 0;
    }
}

void begin_enclosure_display(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const auto frame = m.u32(frame_index);
    DisplayList list{m};
    ctx->r3 = extend(list.cursor);
    m.put32(vertex_cursor,vertex_base+0xc000*frame);
    list.sync();
    list.emit(0xe3000a01,0);          // one cycle
    list.emit(0xd7000000,0);          // disable texturing
    list.emit(0xfcffffff,0xfffe793c); // shade combiner
    list.emit(0xe200001c,0x00552230);
    list.emit(0xd9fcffff,0);
    list.emit(0xd9ffffff,0x00200405);
    list.sync();
    ctx->r4=extend(0xe7000000);
    ctx->r5=extend(0xe3000a01);
    ctx->r6=extend(0xfffe793c);
    ctx->r7=extend(0x00552230);
    ctx->r2 = extend(list.cursor);
}
} // namespace recovered
