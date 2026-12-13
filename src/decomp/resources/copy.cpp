#include "bridge.hpp"

namespace recovered {
// Source precedes destination, unlike memcpy. Word and halfword transfers
// are only used when both addresses can be aligned by the same prefix.
// Retain forward copying even for overlapping ranges.
void resource_copy_bytes(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    uint32_t src = uint32_t(ctx->r4), dst = uint32_t(ctx->r5);
    uint32_t bytes = uint32_t(ctx->r6);
    ctx->r2 = extend(src-dst);
    if (!bytes) return;
    if ((src-dst)&3) {
        while (bytes) {
            const auto byte = m.u8(src++);
            m.put8(dst++,byte);
            ctx->r2 = byte;
            --bytes;
        }
        ctx->r3 = 0;
        ctx->r4 = extend(src);
        ctx->r5 = extend(dst);
        ctx->r6 = extend(0xffffffff);
        return;
    }
    if (dst&1) {
        m.put8(dst++,m.u8(src++));
        --bytes;
    }
    if ((dst&2) && bytes>=2) {
        m.put16(dst,m.u16(src));
        dst+=2; src+=2; bytes-=2;
    }
    for (uint32_t words=bytes/4; words; --words) {
        m.put32(dst,m.u32(src));
        dst+=4; src+=4;
        ctx->r3 = 0;
    }
    if (bytes&2) {
        m.put16(dst,m.u16(src));
        dst+=2; src+=2;
    }
    ctx->r2 = 0;
    if (bytes&1) {
        const auto byte = m.u8(src);
        m.put8(dst,byte);
        ctx->r2 = byte;
    }
    ctx->r4 = extend(src);
    ctx->r5 = extend(dst);
    ctx->r6 = extend(bytes);
    ctx->r7 = extend(0xffffffff);
}
} // namespace recovered
