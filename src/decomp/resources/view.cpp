#include "graphics.hpp"

namespace recovered {
using namespace graphics;

// Prepare the transposed camera basis plus eight facing transforms. The
// three low bits of the node flags select the corresponding matrix.
void set_scene_view(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const auto m = f.mem;
    if (const Address source = uint32_t(ctx->r4)) {
        copy_matrix(m,source,camera);
        ctx->r6 = extend(source+64);
        ctx->r7 = extend(camera+64);
    } else f.call(identity,camera);
    f.call(transpose,camera,view);
    for (unsigned i=0; i<12; i+=4) m.put32(eye+i,m.u32(camera+48+i));

    constexpr Address pitch = facing+64, yaw = facing+128, combined = facing+192;
    copy_matrix(m,camera,pitch);
    const uint32_t cy = m.u32(camera+0x14), sy = m.u32(camera+0x24);
    const uint32_t cx = m.u32(camera), sx = m.u32(camera+8);
    constexpr uint32_t unit = 4096;
    const uint32_t pitch_basis[3][3]{{unit,0,0},{0,cy,0u-sy},{0,sy,cy}};
    const uint32_t yaw_basis[3][3]{{cx,0,sx},{0,unit,0},{0u-sx,0,cx}};
    for (unsigned row=0; row<3; ++row) {
        for (unsigned col=0; col<3; ++col) {
            const auto off = row*16+col*4;
            m.put32(pitch+off,pitch_basis[row][col]);
            m.put32(yaw+off,yaw_basis[row][col]);
        }
    }
    const auto last = copy_matrix(m,camera,combined);
    f.call(identity,facing+256,last[3],cy,cx);
    copy_matrix(m,pitch,pitch+256);
    copy_matrix(m,yaw,yaw+256);
    copy_matrix(m,combined,combined+256);
    for (unsigned i=0; i<8; ++i) {
        const Address matrix = facing+i*64;
        for (unsigned j=0; j<3; ++j) m.put32(matrix+48+4*j,0);
        for (unsigned j=0; j<3; ++j) m.put32(matrix+12+16*j,0);
    }
    ctx->r2 = 0;
    ctx->r3 = 512;
}
} // namespace recovered
