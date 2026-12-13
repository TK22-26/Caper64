#include "score.hpp"

namespace recovered {
using namespace score;
namespace {
constexpr Word used=globals+92, idle=used+4, pool=used+8;
constexpr Word requests=used+12, messages=used+16, capacity=used+20;
constexpr Word pending=used+24, queue=used+32, cartridge=used+56;
constexpr Word allocate=revision(0x8006e1bc,0x8006e20c);
constexpr Word receive=revision(0x800766d0,0x80076720);
constexpr Word scheduler=globals+156, client=scheduler+4;
constexpr Word stack=revision(0x800b0860,0x800b08c0);
constexpr Word audioBuffers=stack+4, commandList=stack+8;
constexpr Word callbacks=revision(0x8009033c,0x8009039c);
constexpr Word lastOutput=callbacks+4;
constexpr Word cacheEntry=20;
}
void initialize_sample_cache(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,56,6,24);
    const Word count=c->r4, bytes=c->r5;
    c->r18=c->r4; c->r19=c->r5;
    f.call(revision(0x800717e0,0x80071830));
    f.put32(cartridge,c->r2);
    c->r4=extend(count*48); f.call(allocate);
    f.put32(requests,c->r2);
    c->r4=extend(count*8); f.call(allocate);
    f.put32(messages,c->r2);
    c->r4=c->r16=extend(count*cacheEntry); f.call(allocate);
    c->r4=c->r2; c->r5=0; c->r6=c->r16;
    f.put32(pool,c->r4);
    f.call(revision(0x8006e210,0x8006e260));
    c->r2=extend(count-1);
    c->r17=0;
    if (int32_t(c->r2)>0) {
        c->r21=extend(~0u); c->r20=c->r2; c->r16=0;
        while (c->r17<c->r20) {
            c->r2=extend(f.u32(pool)+c->r16);
            c->r4=c->r19;
            c->r3=extend(c->r2+cacheEntry);
            f.put32(c->r2+4,c->r3);
            f.put32(c->r2+cacheEntry,c->r2);
            f.call(allocate);
            c->r3=extend(f.u32(pool)+c->r16);
            c->r17++; c->r16+=cacheEntry;
            f.put32(c->r3+16,c->r2);
            c->r2=c->r17<c->r20;
            f.put32(c->r3+12,~0u);
        }
    }
    c->r4=c->r19; f.call(allocate);
    c->r5=extend(f.u32(messages));
    c->r4=extend(queue);
    c->r3=extend(f.u32(pool));
    c->r7=extend(c->r3+c->r17*cacheEntry);
    f.put32(capacity,bytes); f.put32(pending,0); f.put32(used,0);
    f.put32(c->r7+16,c->r2); c->r2=extend(~0u); f.put32(c->r7+12,c->r2);
    f.put32(idle,c->r3);
    c->r6=extend(count*2);
    f.call(revision(0x80076560,0x800765b0));
    c->r2=extend(revision(0x8006dae4,0x8006db34));
    f.finish();
}

void age_sample_cache(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(pending));
    Frame f(ram,c,__func__,32,0,24);
    while (c->r2) {
        c->r4=extend(queue); c->r5=extend(f.frame+16); c->r6=0;
        f.call(receive);
        c->r2=extend(f.u32(pending)-1); f.put32(pending,c->r2);
    }
    c->r3=extend(f.u32(used));
    while (c->r3) {
        const Word page=c->r3;
        c->r2=extend(f.u32(page+8)-1);
        f.put32(page+8,c->r2);
        if (c->r2) { c->r3=extend(f.u32(page+4)); continue; }
        c->r5=extend(f.u32(page+4));
        if (c->r5) f.put32(c->r5,f.u32(page));
        c->r4=extend(f.u32(page));
        if (c->r4) f.put32(c->r4+4,f.u32(page+4));
        else f.put32(used,f.u32(page+4));
        c->r2=extend(f.u32(idle));
        f.put32(page,0); f.put32(idle,page); f.put32(page+4,c->r2);
        c->r3=c->r5;
    }
    f.finish();
}

// Cached pages stay ordered by their starting ROM address. Two successive
// audio frames can share the same transfer without issuing another PI request.
void find_sample_page(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,24,1);
    auto find=[&]() -> Word {
        c->r3=extend(0xff000000);
        Word device;
        if ((c->r4&c->r3)==c->r3) {
            device=f.u32(revision(0x800b58e8,0x800b5948));
            c->r4=extend((c->r4&0xffffff)+0x140000);
        } else {
            if (f.u32(revision(0x800bbabc,0x800bbb1c))&1) return 0;
            device=f.u32(cartridge);
        }
        const Word start=c->r4, end=start+Word(c->r5);
        c->r6=extend(f.u32(used)); c->r7=0; c->r5=extend(end);
        if (c->r6) {
            const auto bytes=f.u32(capacity);
            do {
                c->r3=extend(f.u32(c->r6+12));
                const Word base=c->r3;
                if (start<base) break;
                c->r7=c->r6;
                if (end<=base+bytes) { f.put32(c->r6+8,2); return Word(c->r6); }
                c->r6=extend(f.u32(c->r6+4));
            } while (c->r6);
        }
        const Word page=f.u32(idle);
        c->r16=extend(page);
        if (!page) return f.u32(used);
        f.put32(idle,f.u32(page+4));
        const Word prev=c->r7;
        const Word next=f.u32(prev?prev+4:used);
        if (!prev) f.put32(page,0);
        f.put32(page+4,next);
        if (next) f.put32(next,page);
        if (prev) f.put32(page,prev);
        f.put32(prev?prev+4:used,page);
        const auto slot=f.u32(pending);
        const Word job=f.u32(requests)+24*slot;
        f.put32(page+12,start&~1u); f.put32(page+8,2);
        f.put32(pending,slot+1);
        f.put8(job+2,0); f.put32(job+4,queue);
        f.put32(job+8,f.u32(page+16));
        c->r2=extend(f.u32(capacity)); c->r3=extend(f.u32(page+12));
        c->r4=extend(device); c->r5=extend(job); c->r6=0;
        f.put32(job+16,c->r2); f.put32(job+12,c->r3);
        f.call(revision(0x80071740,0x80071790));
        return page;
    };
    c->r2=extend(find());
    f.finish();
}

void run_audio_task(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,160,0,152);
    const Word input=c->r4;
    c->r5=c->r4; c->r4=extend(f.u32(scheduler));
    const Word reply=f.u32(client)+48;
    c->r6=2;
    f.put32(f.frame+16,0);
    f.put32(f.frame+100,f.frame+120); f.put32(f.frame+24,2); f.put32(f.frame+96,reply);
    f.put32(f.frame+80,f.u32(input));
    c->r7=extend(f.u32(input+4));
    f.put32(f.frame+32,2);
    f.put32(f.frame+40,revision(0x8007ffe0,0x80080040)); f.put32(f.frame+44,208);
    f.put32(f.frame+36,0); f.put32(f.frame+84,c->r7);
    f.put32(f.frame+48,f.u32(input+8));
    c->r3=extend(f.u32(input+12));
    f.put32(f.frame+52,4096); f.put32(f.frame+60,2048);
    for (Word off:{64,68,72,76,88,92}) f.put32(f.frame+off,0);
    f.put32(f.frame+56,c->r3);
    c->r2=2048;
    f.call(revision(0x80076ec0,0x80076f10));
    c->r4=c->r2; c->r5=extend(f.frame+16); c->r6=1;
    f.call(revision(0x80076800,0x80076850));
    c->r4=extend(f.u32(client)+48); c->r5=0; c->r6=1;
    f.call(receive);
    f.finish();
}

void create_audio_worker(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,80,3,64);
    const Word config=c->r4;
    c->r18=c->r4; c->r17=c->r5; c->r16=c->r6;
    const auto voices=f.u32(config+4);
    f.put32(f.frame+28,voices); f.put32(f.frame+24,voices);
    f.put32(f.frame+32,f.u32(config+40));
    c->r4=extend(f.u32(config+56)); c->r5=extend(f.u32(config+60));
    f.call(revision(0x8006d8a0,0x8006d8f0));
    f.put32(f.frame+40,c->r2); f.put8(f.frame+52,c->r16);
    c->r4=extend(f.u32(config+44)); c->r16=0;
    f.call(revision(0x80071ee0,0x80071f30));
    f.put32(f.frame+48,c->r2);
    f.call(revision(0x8006e204,0x8006e254));
    c->r4=extend(revision(0x800c0210,0x800c0270)); c->r5=extend(f.frame+24);
    f.put32(f.frame+44,c->r2);
    f.call(revision(0x8006d050,0x8006d0a0));
    c->r4=extend(f.u32(config+52)); c->r5=extend(f.u32(f.frame+48));
    c->r6=c->r17; c->r7=15;
    f.call(revision(0x8006e2b0,0x8006e300));
    c->r4=extend(f.u32(config+48)*8);
    c->r17=c->r2;
    f.call(allocate);
    f.put32(commandList,c->r2); c->r4=24; f.call(allocate);
    f.put32(audioBuffers,c->r2);
    for (;c->r16<3;c->r16++) {
        c->r4=extend(c->r17*4);
        f.call(allocate);
        c->r3=extend(f.u32(audioBuffers));
        c->r4=extend(c->r3+c->r16*8);
        f.put32(c->r4,c->r2);
        c->r2=c->r16<2;
    }
    c->r4=8192; f.call(allocate);
    c->r16=extend(scheduler+16);
    c->r4=c->r16; c->r5=3; c->r6=extend(revision(0x8006dfe8,0x8006e038)); c->r7=0;
    f.put32(f.frame+16,c->r2+8192);
    c->r3=extend(f.u32(config+12));
    f.put32(stack,c->r2); f.put32(f.frame+20,c->r3);
    f.call(revision(0x80077840,0x80077890));
    c->r4=c->r16;
    f.call(revision(0x80077a00,0x80077a50));
    f.finish();
}

void audio_worker_loop(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r3=extend(m.u32(commandList)); c->r4=extend(m.u32(callbacks));
    Frame f(ram,c,__func__,64,4,40);
    f.put32(f.frame+24,revision(0x80083990,0x800839f0));
    f.put32(f.frame+28,revision(0x800929d0,0x80092a30));
    f.put32(f.frame+16,c->r3);
    c->r17=0; c->r19=extend(0x80000000);
    c->r2=extend(f.u32(c->r4));
    f.call(c->r2);
    for (;;) {
        c->r2=extend(f.u32(f.u32(callbacks)+4));
        f.call(c->r2);
        f.call(revision(0x80071ed0,0x80071f20));
        c->r16=c->r2;
        f.call(revision(0x80071ec0,0x80071f10));
        c->r16&=c->r19;
        c->r18=Word(c->r2)>>2;
        if (c->r16) continue;
        f.call(revision(0x8006da14,0x8006da64));
        c->r4=extend(f.u32(lastOutput));
        c->r2=f.u32(f.frame+32)!=0;
        c->r3=c->r4 && c->r2;
        if (c->r3) {
            c->r5=extend(f.u32(c->r4+4)*4);
            c->r4=extend(f.u32(c->r4));
            f.call(revision(0x80072000,0x80072050));
        }
        c->r2=extend(f.u32(audioBuffers)); c->r4=c->r18;
        c->r3=c->r17*8;
        c->r16=extend(c->r2+c->r3);
        f.call(revision(0x8006e354,0x8006e3a4));
        c->r4=extend(f.u32(c->r16));
        f.put32(c->r16+4,c->r2);
        f.call(revision(0x80076190,0x800761e0));
        c->r4=extend(f.u32(commandList));
        c->r7=extend(f.u32(c->r16+4));
        c->r5=extend(f.frame+32); c->r6=c->r2;
        f.call(revision(0x80070f10,0x80070f60));
        c->r3=extend(f.u32(f.frame+32)); c->r4=c->r2;
        if (c->r3) {
            const auto start=f.u32(commandList);
            c->r3=extend(f.u32(callbacks));
            f.put32(f.frame+20,(Word(c->r4)-start)&~7u);
            c->r2=extend(f.u32(c->r3+8)); c->r4=extend(f.frame+16);
            f.call(c->r2);
            f.put32(lastOutput,c->r16);
        }
        c->r3=c->r17+1;
        c->r17=c->r3%3;
    }
}
} // namespace recovered
