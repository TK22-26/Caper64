#include "scene.hpp"

namespace recovered {
using namespace scene;

namespace {
constexpr Address default_event = 0x80039E98;

struct Animation {
    Frame& f;
    Address nodes;
    Address subject;
    Address event;
    bool dispatch;

    Address transform(Address command, uint8_t mask) {
        // The low three bits encode the vectors actually present, packed
        // without padding in rotation, translation, scale order.
        constexpr uint32_t channels[]{0x6c,0x60,Node::scale};
        const auto m = f.mem;
        Address input = command+2;
        for (unsigned channel=0; channel<3; ++channel) {
            if (!(mask&(1u<<channel))) continue;
            for (unsigned axis=0; axis<3; ++axis) {
                const unsigned index = m.u8(command+1);
                const Address node = m.u32(nodes+4*index);
                const uint32_t value = uint32_t(int32_t(m.s16(input)));
                input += 2;
                const bool scale = channel==2;
                // Scale uses Q10 on disk and Q12 on a live node.
                const uint32_t result = scale ? value<<2 : value;
                m.put32(node+channels[channel]+4*axis,result);
                f.cpu.r3 = extend(scale ? result : node);
            }
        }
        return input;
    }

    Address execute(Address command) {
        const auto m = f.mem;
        const unsigned op = m.u8(command);
        f.cpu.r3 = extend(op-1);
        if (op>=1 && op<=7) return transform(command,uint8_t(op));
        switch (op) {
        case 8: {
            if (dispatch) {
                const auto id = m.u16(command+2);
                if (event) f.call(event,subject,id);
                else f.call(default_event,subject,id,0);
            }
            return command+4;
        }
        case 16: {
            const uint32_t high = m.u16(command+4);
            const uint32_t low = m.u16(command+6);
            const unsigned index = m.u8(command+1);
            const unsigned slot = m.u16(command+2);
            const Address node = m.u32(nodes+4*index);
            const Address destination = m.u32(node+Node::dependencies)+4*slot;
            const Address data = (high<<16)|low;
            m.put32(destination,data);
            f.cpu.r3 = extend(destination);
            f.cpu.r4 = extend(data);
            f.cpu.r5 = low;
            return command+8;
        }
        case 17: {
            const unsigned index = m.u8(command+1);
            const unsigned enable = m.u16(command+2);
            f.call(set_tree_flag,m.u32(nodes+4*index),enable);
            return command+4;
        }
        default:
            // Reserved values still count toward the frame command count.
            return command;
        }
    }

    void apply(Address frame) {
        Address command = frame+4;
        for (unsigned i=0; i<f.mem.u16(frame); ++i) command = execute(command);
    }
};
} // namespace

void animation_apply_frame(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,64,32,7};
    const Address stream = uint32_t(ctx->r6);
    const uint32_t index = uint32_t(ctx->r7);
    Animation animation{f,uint32_t(ctx->r5),uint32_t(ctx->r4),f.mem.u32(f.sp+80),true};
    Address frame = stream+8;
    if (index) {
        const unsigned count = f.mem.u32(stream);
        ctx->r6 = extend(count);
        for (unsigned i=0; i<index && i<count; ++i) frame += f.mem.u16(frame+2);
    }
    animation.apply(frame);
    ctx->r2 = 0;
}

void animation_seek_frame(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,64,24,8};
    Animation animation{f,uint32_t(ctx->r4),0,0,false};
    const Address stream = uint32_t(ctx->r5);
    const uint32_t wanted = uint32_t(ctx->r6);
    Address frame = stream+8;
    // Poses are sparse. Seeking replays every change up to and including
    // the selected frame, suppressing the event callbacks along the way.
    for (unsigned i=0; i<f.mem.u32(stream); ++i) {
        animation.apply(frame);
        frame += f.mem.u16(frame+2);
        if (i==wanted) {
            ctx->r2 = 1;
            return;
        }
    }
    ctx->r2 = 0;
}
} // namespace recovered
