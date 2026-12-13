#include "io.hpp"

namespace recovered {
using namespace io;

namespace {
constexpr Address load_task = revision(0x800769E0,0x80076A30);
constexpr Address start_task = revision(0x80076BEC,0x80076C3C);
constexpr Address yielded = revision(0x80076C40,0x80076C90);

struct Worker : Frame {
    Address state, message, response;

    Worker(uint8_t* ram, recomp_context* ctx, const char* name, uint32_t size, unsigned count)
        : Frame(ram,ctx,name,size,24,count), state(uint32_t(ctx->r4)),
          message(sp+16), response(sp+20) {
        permanent = true;
    }

    void receive_task(uint32_t queue) {
        call(receive,state+queue,message,1);
    }
    void await_signal(uint32_t queue) {
        call(receive,state+queue,response,1);
    }
    void complete() {
        const Address task=mem.u32(message);
        const Address queue=mem.u32(task+0x50);
        const uint32_t result=mem.u32(task+0x54);
        call(send,queue,result,1);
    }
};
} // namespace

// Audio has priority. If graphics finished before acknowledging a yield,
// relay the already-consumed SP completion to the graphics thread.
void scheduler_audio_worker(uint8_t* ram, recomp_context* ctx) {
    Worker f{ram,ctx,__func__,56,6};
    const auto state=f.state;
    constexpr unsigned stop_audio=revision(1,2);
    enum class Graphics { idle, suspended, finished };
    ctx->r17=extend(state);
    ctx->r19=extend(f.response);
    ctx->r20=extend(state+0xb8);
    ctx->r21=stop_audio;
    f.mem.put32(f.response,0);
    f.mem.put32(f.message,0);
    for (;;) {
        f.receive_task(0x10);
        if (f.mem.u32(state+4)!=stop_audio) {
            auto disposition=Graphics::idle;
            ctx->r16=0;
            f.call(revision(0x80075B70,0x80075BC0)); // write back data cache
            const Address graphics=f.mem.u32(state+0x674);
            ctx->r18=extend(graphics);
            if (graphics) {
                ctx->r16=2;
                f.call(revision(0x80076C20,0x80076C70));
                f.await_signal(0xb8);
                disposition=f.call(yielded,graphics+16) ? Graphics::suspended : Graphics::finished;
                ctx->r16=unsigned(disposition);
            }
            const Address audio=f.mem.u32(f.message);
            f.mem.put32(state+0x678,audio);
            f.call(load_task,audio+16);
            f.call(start_task,f.mem.u32(f.message)+16);
            f.await_signal(0xb8);
            f.mem.put32(state+0x678,0);

            switch (disposition) {
            case Graphics::idle:
                if (f.mem.u32(state+0x67c)) f.call(send,state+0x128,f.response,1);
                break;
            case Graphics::suspended:
                ctx->r16=extend(graphics+16);
                f.call(load_task,graphics+16);
                f.call(start_task,graphics+16);
                break;
            case Graphics::finished:
                f.call(send,state+0xb8,f.response,1);
                break;
            }
        }
        f.complete();
    }
}

void scheduler_graphics_worker(uint8_t* ram, recomp_context* ctx) {
    Worker f{ram,ctx,__func__,40,2};
    const auto state=f.state;
    ctx->r16=extend(state);
    ctx->r17=extend(f.response);
    f.mem.put32(f.response,0);
    for (;;) {
        f.receive_task(0x48);
        const auto reset=f.mem.u32(state+4);
        if constexpr (revision(1,0)) ctx->r3=extend(reset);
        if (revision(reset==1,reset!=0)) {
            f.complete();
            continue;
        }
        f.call(0x80054E50,state,f.mem.u32(f.message));

        // Publish a waiting task before enabling interrupts. The audio
        // worker will wake us on its handoff queue.
        auto mask=f.call(entry::set_mask,1);
        const Address audio=f.mem.u32(state+0x678);
        ctx->r3=extend(audio);
        if (audio) {
            f.mem.put32(state+0x67c,f.mem.u32(f.message));
            f.call(entry::set_mask,mask);
            f.await_signal(0x128);
            mask=f.call(entry::set_mask,1);
            f.mem.put32(state+0x67c,0);
        }
        f.call(entry::set_mask,mask);

        mask=f.call(entry::set_mask,1);
        const Address task=f.mem.u32(f.message);
        ctx->r3=extend(task);
        f.mem.put32(state+0x674,task);
        f.call(entry::set_mask,mask);
        f.call(load_task,f.mem.u32(f.message)+16);
        f.call(start_task,f.mem.u32(f.message)+16);
        f.await_signal(0xb8);
        mask=f.call(entry::set_mask,1);
        f.mem.put32(state+0x674,0);
        f.call(entry::set_mask,mask);
        f.await_signal(0xf0);

        if (f.mem.u32(f.mem.u32(f.message)+8)&0x40) {
            if (f.mem.u32(state+0x680)) {
                f.call(black,0);
                f.mem.put32(state+0x680,0);
            }
            f.call(revision(0x80078780,0x800787D0),f.mem.u32(f.mem.u32(f.message)+12));
        }
        f.complete();
    }
}

void scheduler_video_worker(uint8_t* ram, recomp_context* ctx) {
    Worker f{ram,ctx,__func__,revision(56,48),revision(6,4)};
    const auto state=f.state;
    constexpr uint32_t retrace=666, pre_nmi=669, broadcast=0x80054EDC;
    ctx->r16=extend(state);
    ctx->r17=1;
    if constexpr (revision(1,0)) {
        ctx->r18=5; ctx->r19=2;
        ctx->r20=pre_nmi; ctx->r21=retrace;
    } else {
        ctx->r18=pre_nmi; ctx->r19=retrace;
    }
    f.mem.put32(f.message,0);
    for (;;) {
        f.receive_task(0x80);
        const uint32_t event=f.mem.u32(f.message);
        ctx->r2=extend(event);
        if (event==retrace) {
            f.call(broadcast,state,state+12);
            const auto stage=f.mem.u32(state+4);
            ctx->r3=extend(stage);
            if (!stage) continue;

            const auto frames=f.mem.u32(state);
            ctx->r2=extend(frames-1);
            if (frames) {
                f.mem.put32(state,frames-1);
            } else if (stage==1 && !f.call(revision(0x8007B5F0,0x8007B650),state+0x80)) {
                ctx->f12.fl=1.0f;
                f.mem.put32(state+4,2);
                f.call(revision(0x80078730,0x80078780),state+0x80);
                f.call(black,1);
            }
        } else if (event==pre_nmi) {
            // Revision 1.1 delays shutdown according to video standard
            // and the number of retraces per message.
            uint32_t delay=5;
            if constexpr (revision(0,1)) {
                const unsigned retraces=f.mem.u32(0x80000300) ? 30 : 25;
                const auto interval=f.mem.u32(state+8);
                ctx->r3=extend(interval);
                if (!interval) do_break(0x800552BC);
                delay=retraces/interval-3;
            }
            f.mem.put32(state,delay);
            f.mem.put32(state+4,1);
            f.call(broadcast,state,state+14);
        }
    }
}

void controller_worker(uint8_t* ram, recomp_context* ctx) {
    Worker f{ram,ctx,__func__,revision(40,48),revision(3,5)};
    constexpr unsigned poll=1, reading=2, halt=3;
    bool halted=false;
    if constexpr (revision(1,0)) {
        ctx->r16=extend(serial_queue); ctx->r17=reading; ctx->r18=poll;
    } else {
        ctx->r16=0; ctx->r17=extend(serial_queue); ctx->r18=reading;
        ctx->r19=halt; ctx->r20=poll;
    }
    for (;;) {
        f.call(receive,pad_queue,f.message,1);
        if (halted) continue;
        const int command=f.mem.s16(f.mem.u32(f.message));
        ctx->r2=extend(command);
        if (command!=poll) {
            if (revision(0,1) && command==halt) {
                halted=true;
                ctx->r16=1;
            }
            continue;
        }
        const auto busy=f.mem.u32(serial_busy);
        ctx->r2=extend(busy);
        if (busy) continue;
        f.mem.put32(serial_busy,reading);
        f.call(revision(0x80075C40,0x80075C90),serial_queue);
        f.call(receive,serial_queue,serial_queue+56,1);
        f.call(revision(0x80075CC8,0x80075D18),pad_samples);
        f.mem.put32(serial_busy,0);
    }
}
} // namespace recovered
