#include "scene.hpp"

namespace recovered {
using namespace player;
using scene::engine;
using scene::data;
namespace {
constexpr Address scheduler=data(0x800C0DC0), retraces=data(0x80094790), completed=data(0x800947A8);
constexpr Address receive=engine(0x800766D0), send=engine(0x80076800);
constexpr Address bootMemory=data(0x800C01D0);
}

void run_initial_thread(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s1,Frame::ra,Frame::s0});
    const Word argument=Word(ctx->r4);
    if(!frame.call(engine(0x80059950))) return;
    constexpr Address thread=data(0x800C0498);
    ctx->r16=extend(thread);
    ctx->r17=extend(argument);
    frame.call(engine(0x80077840),{thread,2,0x80038ADC,argument,data(0x800BFAC0),10});
    frame.call(engine(0x80077A00),{thread});
    frame.call(engine(0x80077930),{0,1});
    frame.suspended=true;
    pause_self(ram);
    frame.suspended=false;
}

void start_game_thread(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x18,{Frame::ra,Frame::s0});
    frame.call(data(0x8007B6C8));
    const Address thread=data(0x800C0B78);
    frame.call(engine(0x80077840),{thread,1,0x80038860,0,bootMemory,10});
    frame.call(engine(0x80077A00),{thread});
}

void check_tv_standard(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x48,0x20,{Frame::ra,Frame::s7,Frame::s6,Frame::s5,Frame::s4,
                                            Frame::s3,Frame::s2,Frame::s1,Frame::s0});
    const Word standard=frame.mem.u32(0x80000300);
    ctx->r3=extend(standard);
    ctx->r2=standard==1 || int32_t(standard)<2;
    if(standard!=0) return;
    // Both framebuffers receive the unsupported-TV message. The original
    // PAL branch stops here instead of entering the NTSC title loop.
    for(unsigned page=0;page<2;++page) {
        frame.call(engine(0x80060D4C),{world::projection,1});
        const Address image=frame.call(scene::findTexture,{frame.mem.u32(world::archive),data(0x80092CA4)});
        frame.mem.put32(data(0x80084F30),image);
        frame.call(engine(0x80068BC0),{data(0x80084F20),50,120,data(0x80092CAC),196,196,196,255});
        frame.call(engine(0x80061284),{data(0x800C0768)});
    }
    // This hand-off can suspend the thread permanently. Save the live
    // argument registers as the generated terminal pause does.
    ctx->r16=196; ctx->r17=extend(data(0x80084F30));
    ctx->r18=extend(data(0x800C0768)); ctx->r19=255;
    ctx->r20=extend(data(0x80092CAC)); ctx->r21=extend(data(0x80084F20));
    ctx->r22=extend(data(0x80092CA4)); ctx->r23=extend(world::projection);
    frame.suspended=true;
    pause_self(ram);
    frame.suspended=false;
}

void initialize_game_memory(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    constexpr Address heap=data(0x800C2B80);
    ctx->r2=frame.call(0x80054DD8,{heap,0x8038F800-heap}) && frame.call(engine(0x80055738),{bootMemory,12});
}

void register_audio_queues(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::s0,Frame::ra});
    frame.call(engine(0x80076560),{retraces,data(0x800947C0),8});
    frame.call(engine(0x80076560),{completed,data(0x800947E0),8});
    frame.call(revision(0x800552D8,0x80055300),{scheduler,data(0x80094784),retraces});
}

void wait_audio_retraces(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s0,Frame::ra,Frame::s1});
    const Address message=frame.sp+0x10;
    for(unsigned i=0;i<2;++i) {
        do {
            frame.call(receive,{retraces,message,1});
            if(i) frame.call(receive,{retraces,0,0});
        } while(frame.mem.s16(frame.mem.u32(message))!=1);
    }
    ctx->r2=1;
}

void submit_audio_task(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::ra,Frame::s1,Frame::s0});
    auto mem=frame.mem;
    const Address source=Word(ctx->r4);
    constexpr Address task=data(0x800BB6A0), bootCode=data(0x8007FFE0);
    mem.put32(task+0x40,mem.u32(source));
    mem.put32(task+0x44,mem.u32(source+4));
    mem.put32(task+0x20,mem.u32(source+8));
    const Address samples=mem.u32(source+12);
    mem.put32(task,0);
    mem.put32(task+0x54,frame.sp+0x10);
    mem.put32(task+8,2);
    mem.put32(task+0x10,2);
    mem.put32(task+0x1C,data(0x800800B0)-bootCode);
    mem.put32(task+0x24,0x1000);
    mem.put32(task+0x50,completed);
    mem.put32(task+0x18,bootCode);
    mem.put32(task+0x14,0);
    mem.put32(task+0x2C,0x800);
    for(Word offset:{0x30u,0x34u,0x38u,0x3Cu,0x48u,0x4Cu}) mem.put32(task+offset,0);
    mem.put32(task+0x28,samples);
    ctx->r3=extend(bootCode);
    const Address queue=frame.call(revision(0x800553B0,0x800553D8),{scheduler,samples});
    frame.call(send,{queue,task,1});
    frame.call(receive,{completed,0,1});
}
} // namespace recovered
