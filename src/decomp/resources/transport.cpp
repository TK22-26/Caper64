#include "io.hpp"
#include <algorithm>

namespace recovered {
using namespace io;

namespace {
constexpr Address invalidate = revision(0x80075AC0,0x80075B10);
constexpr Address pi_read = revision(0x80071E10,0x80071E60);
constexpr Address current_buffer = revision(0x80078150,0x800781A0);
constexpr Address next_buffer = revision(0x80078190,0x800781E0);
constexpr Address init_manager = revision(0x800781D0,0x80078220);
constexpr Address set_mode = revision(0x80078570,0x800785C0);
constexpr Address configure_retrace = revision(0x80078510,0x80078560);
constexpr Address set_features = revision(0x800785C0,0x80078610);
constexpr Address scheduler_init = revision(0x800553CC,0x800553F4);
constexpr uint32_t clients=0x670;

void copy_video_mode(Frame& f, Address destination, Address source) {
    // A VI mode consists of 80 bytes including two field configurations.
    const auto m = f.mem;
    for (unsigned i=0; i<80; i+=16) {
        std::array<uint32_t,4> row;
        for (unsigned j=0; j<4; ++j) row[j]=m.u32(source+i+4*j);
        for (unsigned j=0; j<4; ++j) m.put32(destination+i+4*j,row[j]);
    }
    f.cpu.r7 = extend(destination+80);
}
} // namespace

void resource_rom_transfer(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,88,64,5};
    uint32_t source = uint32_t(ctx->r4), remaining = uint32_t(ctx->r6);
    Address destination = uint32_t(ctx->r5);
    while (remaining) {
        const uint32_t piece = std::min(remaining,8192u);
        f.call(invalidate,destination,piece);
        f.mem.put32(f.sp+16,destination);
        f.mem.put32(f.sp+20,piece);
        f.mem.put32(f.sp+24,cart_queue);
        f.call(pi_read,f.sp+32,0,0,source);
        f.call(receive,cart_queue,f.sp+56,1);
        source += piece;
        destination += piece;
        remaining -= piece;
    }
}

void resource_store_cart_word(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    constexpr Address pi_status = 0xa4600010;
    while (m.u32(pi_status)&3) {}
    const auto address = (0xb0000000u+uint32_t(ctx->r4)) & 0xbffffffcu;
    m.put32(address,uint32_t(ctx->r5));
    ctx->r4 = extend(address);
    ctx->r2 = extend(0xbffffffc);
    ctx->r3 = extend(pi_status);
}

void resource_store_cart_range(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,3};
    Address source = uint32_t(ctx->r4);
    uint32_t offset = uint32_t(ctx->r5), bytes = uint32_t(ctx->r6);
    f.call(invalidate,source,bytes);
    // The caller supplies a whole number of words.
    while (bytes) {
        f.call(0x80054AF0,offset,f.mem.u32(source));
        source += 4;
        offset += 4;
        bytes -= 4;
    }
}

void scheduler_wait_framebuffer(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,48,32,3};
    const Address state = uint32_t(ctx->r4);
    const Address buffer = f.mem.u32(uint32_t(ctx->r5)+12);
    const Address queue = state+0x128, client = f.sp+16, message = f.sp+24;
    f.mem.put32(message,0);
    while (f.call(current_buffer)==buffer || f.call(next_buffer,state)==buffer) {
        f.call(add_client,state,client,queue);
        f.call(receive,queue,message,1);
        f.call(remove_client,state,client);
    }
    ctx->r4 = extend(state);
}

void scheduler_notify_clients(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    const Address state = uint32_t(ctx->r4);
    const uint32_t message = uint32_t(ctx->r5);
    for (Address client=f.mem.u32(state+clients); client; client=f.mem.u32(client))
        f.call(send,f.mem.u32(client+4),message,0);
}

void scheduler_add_client(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,3};
    const Address head = uint32_t(ctx->r4)+clients;
    const Address client = uint32_t(ctx->r5), queue = uint32_t(ctx->r6);
    const auto previous = f.call(entry::set_mask,1);
    f.mem.put32(client+4,queue);
    const auto old = f.mem.u32(head);
    f.mem.put32(client,old);
    f.mem.put32(head,client);
    ctx->r3 = extend(old);
    f.call(entry::set_mask,previous);
}

void scheduler_remove_client(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    const Address head = uint32_t(ctx->r4)+clients;
    const Address target = uint32_t(ctx->r5);
    const auto mask = f.call(entry::set_mask,1);
    Address previous = 0, client = f.mem.u32(head);
    while (client && client!=target) {
        previous = client;
        client = f.mem.u32(client);
    }
    if (client) f.mem.put32(previous ? previous : head,f.mem.u32(client));
    ctx->r3 = extend(client);
    f.call(entry::set_mask,mask,previous);
}

void scheduler_audio_queue(uint8_t*, recomp_context* ctx) {
    ctx->r2 = extend(uint32_t(ctx->r4)+16);
}

void scheduler_graphics_queue(uint8_t*, recomp_context* ctx) {
    ctx->r2 = extend(uint32_t(ctx->r4)+72);
}

void scheduler_request_reset(uint8_t* ram, recomp_context* ctx) {
    Memory m{ram,__func__};
    m.put32(uint32_t(ctx->r4)+0x680,1);
    ctx->r2 = 1;
}

void scheduler_initialize(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,24,6};
    const auto m = f.mem;
    const Address state = uint32_t(ctx->r4), mode = uint32_t(ctx->r5);
    const uint32_t retrace_interval = uint8_t(ctx->r6);
    m.put32(state+0x680,1);
    m.put16(state+12,1);
    m.put32(state+0x674,0);
    m.put32(state+0x678,0);
    m.put32(state+0x67c,0);
    m.put32(state+clients,0);
    m.put16(state+14,3);
    m.put32(state+8,retrace_interval);
    m.put32(state+4,0);
    for (const auto offset : {0x80,0xb8,0xf0,0x48,0x10,0x128}) {
        const Address queue = state+offset;
        f.call(create_queue,queue,queue+24,8);
    }
    f.call(init_manager,254);
    f.call(set_mode,mode);
    f.call(black,1);
    f.call(configure_retrace,state+0x80,666,retrace_interval);
    f.call(subscribe,4,state+0xb8,667);  // SP
    f.call(subscribe,9,state+0xf0,668);  // DP
    f.call(subscribe,14,state+0x80,669); // pre-NMI
    spawn(f,state+0x160,19,vi_worker,state,revision(0x800B7900,0x800B7960),120);
    spawn(f,state+0x310,18,audio_worker,state,revision(0x800B5810,0x800B5870),110);
    spawn(f,state+0x4c0,17,graphics_worker,state,revision(0x800B9910,0x800B9970),100);
}

void initialize_video_scheduler(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    constexpr Address video_mode = revision(0x800BAFE0,0x800BB040);
    constexpr Address pi_manager = revision(0x800713C0,0x80071410);
    f.call(pi_manager,150,revision(0x800C1450,0x800C14B0),revision(0x800B5820,0x800B5880),50);
    f.call(create_queue,retrace_messages,revision(0x800B3290,0x800B32F0),8);
    f.call(create_queue,revision(0x800C01E0,0x800C0240),revision(0x800BB068,0x800BB0C8),8);
    switch (f.mem.u32(0x80000300)) {
    case 0: copy_video_mode(f,video_mode,revision(0x80090EC0,0x80090F20)); break;
    case 1: copy_video_mode(f,video_mode,revision(0x80090A60,0x80090AC0)); break;
    case 2: copy_video_mode(f,video_mode,revision(0x80091320,0x80091380)); break;
    }
    f.mem.put32(video_mode+8,480);
    f.mem.put32(video_mode+32,768);
    for (uint32_t field : {40,60}) {
        f.mem.put32(video_mode+field,960);
        f.mem.put32(video_mode+field+4,1024);
    }
    ctx->r3 = 960;
    f.call(scheduler_init,scheduler,video_mode,1);
    f.call(add_client,scheduler,revision(0x800B3240,0x800B32A0),retrace_messages);
    for (const auto feature : {2,8,16,64}) f.call(set_features,feature);
    ctx->r2 = 1;
}

void resource_identity_matrix(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const Address matrix = uint32_t(ctx->r4);
    for (unsigned i=0; i<16; ++i)
        m.put32(matrix+4*i,(i==0 || i==5 || i==10) ? 4096 : 0);
    ctx->r2 = 4096;
}
} // namespace recovered
