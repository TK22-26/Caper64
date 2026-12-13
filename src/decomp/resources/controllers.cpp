#include "io.hpp"

namespace recovered {
using namespace io;

void controller_post_command(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    f.mem.put16(pad_request,6);
    f.mem.put16(pad_request+2,uint16_t(ctx->r4));
    f.mem.put32(pad_request+4,uint32_t(ctx->r5));
    f.mem.put32(pad_request+8,uint32_t(ctx->r6));
    f.mem.put32(pad_request+12,uint32_t(ctx->r7));
    ctx->r3 = extend(pad_request);
    f.call(send,pad_queue,pad_request,0);
}

void controller_post_port(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    f.mem.put16(pad_request,5);
    f.mem.put16(pad_request+2,uint16_t(ctx->r4));
    f.call(send,pad_queue,pad_request,0);
}

void controller_copy_input(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    const Address destination = uint32_t(ctx->r4);
    f.call(transfer,pad_samples,destination,6*f.mem.u32(pad_count));
    ctx->r2 = 1;
}

void controller_serial_queue(uint8_t*, recomp_context* ctx) {
    ctx->r2 = extend(serial_queue);
}

void controller_lock_serial(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const Address queue = f.call(get_queue);
    const auto busy = f.mem.u32(serial_busy);
    ctx->r3 = extend(busy);
    if (busy) while (f.mem.u32(serial_busy)) {}
    f.mem.put32(serial_busy,1);
    // Discard stale SI notifications before issuing the next operation.
    while (f.call(receive,queue,0,0)==0) {}
}

void controller_unlock_serial(uint8_t* ram, recomp_context* ctx) {
    Memory m{ram,__func__};
    m.put32(serial_busy,0);
}

void controller_initialize(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,80,40,9};
    const auto m = f.mem;
    const Address count = uint32_t(ctx->r4);
    m.put32(f.sp+36,uint32_t(ctx->r5));
    m.put32(count,0);
    f.call(create_queue,serial_queue,serial_queue+56,8);
    f.call(subscribe,5,serial_queue,0);
    f.call(revision(0x80075E20,0x80075E70),serial_queue,f.sp+24,status);

    // Ports are contiguous. An absent or unsupported controller ends
    // the scan, even if a later port has a controller plugged in.
    for (unsigned i=0; i<4; ++i) {
        const Address device = status+4*i;
        const Address pak = motor_data+104*i;
        const Address has_motor = pad_client+8+24*i;
        const bool present = (m.u8(f.sp+24)&(1u<<i)) && !(m.u8(device+3)&8)
                             && (m.u16(device)&0x1f07)==5;
        ctx->r3 = i<3;
        if (!present) break;
        m.put32(count,m.u32(count)+1);
        m.put32(has_motor,0);
        if (f.call(init_pak,serial_queue,pak,i)==11 && f.call(init_motor,serial_queue,pak,i)==0)
            m.put32(has_motor,1);
        ctx->r3 = i<3;
    }
    const uint32_t connected = m.u32(count);
    m.put32(pad_count,connected);
    f.call(revision(0x80076130,0x80076180),connected&255);
    f.call(create_queue,pad_queue,pad_queue+48,8);
    f.call(add_client,scheduler,pad_client,pad_queue);
    const auto priority = m.u32(f.sp+36);
    m.put32(serial_busy,0);
    spawn(f,pad_thread,1,pad_worker,0,revision(0x800BB460,0x800BB4C0),priority);
    ctx->r2 = 1;
}

void controller_detect_accessory(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,144,120,4};
    const uint32_t port = uint32_t(ctx->r4);
    const bool controller_only = ctx->r5!=0;
    f.call(lock);
    f.call(revision(0x80075BA0,0x80075BF0),serial_queue);
    f.call(receive,serial_queue,0,1);
    f.call(revision(0x80075C20,0x80075C70),status);

    const Address device = status+4*port;
    uint32_t result = 0;
    ctx->r3 = extend(4*port);
    if (!(f.mem.u8(device+3)&8)) {
        const auto type = f.mem.u16(device)&0x1f07;
        ctx->r3 = 5;
        if (type==5) {
            result = 2;
            if (!controller_only) {
                const Address pak = f.sp+16;
                const auto code = f.call(init_pak,serial_queue,pak,port);
                ctx->r3 = 11;
                ctx->r4 = extend(serial_queue);
                if (code==11) {
                    result = 1;
                    if (f.call(init_motor,serial_queue,pak,port)==0) result = 3;
                    else if (f.call(revision(0x80078BC0,0x80078C20),serial_queue,pak,port)==0)
                        result = 4;
                }
            }
        }
    }
    f.call(unlock);
    ctx->r2 = result;
}
} // namespace recovered
