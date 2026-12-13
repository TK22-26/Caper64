#include "audio_filter.h"

namespace recovered {
using namespace audio;

namespace {
struct SampleSource : Calls {
    uint32_t filter, output, stack;
    CommandList list;

    uint32_t wave() const { return mem.u32(filter+40); }
    uint32_t sample() const { return mem.u32(filter+56); }
    uint32_t offset() const { return mem.u32(filter+60); }
    uint32_t address() const { return mem.u32(filter+68); }
    void position(uint32_t samples) const { mem.put32(filter+56,samples); }
    void frame_offset(uint32_t samples) const { mem.put32(filter+60,samples); }
    void seek(uint32_t at) const { mem.put32(filter+68,at); }
    void advance_output(uint32_t bytes) const { mem.put16(output,mem.u16(output)+bytes); }

    void consume_loop() const {
        const auto repeats = mem.u32(filter+36);
        if (repeats && repeats != 0xffffffffu) mem.put32(filter+36,repeats-1);
    }
    uint32_t loop_length() const {
        const auto end = mem.u32(filter+32);
        return end - mem.u32(filter+28);
    }

    void decode(uint32_t samples,uint32_t encoded,uint32_t destination,bool loop) {
        mem.put32(stack+16,int16_t(destination));
        mem.put32(stack+20,0);
        mem.put32(stack+24,mem.u32(filter+64) | (loop ? 2 : 0));
        call(decode_block,list.next,filter,samples,encoded);
        list.next = cpu.r2;
    }

    void first_block(uint32_t samples,uint32_t bytes) {
        decode(samples,bytes,mem.s16(output),false);
        const auto skip = offset();
        advance_output(skip ? skip*2 : 32);
    }

    // Each nine-byte ADPCM frame produces sixteen signed samples. A partial
    // frame left in the decoder's history can satisfy part of the next pull.
    static uint32_t frames(uint32_t samples) { return (samples+15) >> 4; }

    void wrapped_adpcm(uint32_t requested,uint32_t chunk,uint32_t need) {
        auto blocks = frames(need);
        first_block(need,blocks*9);

        const auto skip = mem.u32(filter+28) & 15;
        const auto start = mem.u32(filter+28);
        const auto block = (mem.u32(filter+28) >> 4) + 1;
        frame_offset(skip);
        const auto data = mem.u32(wave());
        position(start);
        seek(data + block*9);
        uint32_t destination = mem.s16(output);
        while (int32_t(chunk) < int32_t(requested)) {
            const auto scratch = (destination + (blocks+1)*32) & ~31u;
            destination += chunk*2;
            consume_loop();
            requested -= chunk;
            chunk = shorter(requested,loop_length());
            need = positive(chunk + offset() - 16);
            blocks = frames(need);
            decode(need,blocks*9,scratch,true);
            list.move(scratch + offset()*2,destination,chunk*2);
        }
        const auto next = sample() + requested;
        const auto within = offset() + requested;
        position(next);
        const auto stream = address();
        frame_offset(within & 15);
        cpu.r3 = extend(blocks*9);
        seek(stream + blocks*9);
    }

    void final_adpcm(uint32_t requested,uint32_t history,uint32_t blocks) {
        const auto info = wave();
        const auto end = address() + blocks*9;
        const auto base = mem.u32(info);
        const auto overrun = positive(end - base - mem.u32(info+4));
        const auto samples = blocks * 16;
        const auto pad = shorter(overrun / 9 * 16,samples + history);
        const bool decode_any = int32_t(pad & ~15u) < int32_t(requested);
        if (decode_any) {
            first_block(samples-pad,blocks*9-overrun);
            const auto next = sample() + requested;
            const auto within = offset() + requested;
            position(next);
            const auto stream = address();
            frame_offset(within & 15);
            cpu.r3 = extend(stream + blocks*9);
            seek(cpu.r3);
        } else {
            const auto stream = address();
            cpu.r3 = extend(blocks*9);
            frame_offset(0);
            seek(stream + blocks*9);
        }
        if (pad) {
            frame_offset(0);
            const auto destination = mem.s16(output) + (decode_any ? (samples + history - pad)*2 : 0);
            list.clear(destination,pad*2);
            cpu.r3 = extend(silence);
        }
    }

    void pull_adpcm(uint32_t requested) {
        if (!requested) return;
        const auto bytes = mem.u32(filter+44);
        mem.put32(list.next,load_book | (bytes & operand));
        const auto book = mem.u32(wave()+16);
        mem.put32(list.next+4,(book+8) & physical);
        list.next += 8;

        const auto cursor = sample(), end = mem.u32(filter+32);
        const bool wrap = end < cursor + requested && mem.u32(filter+36);
        const auto chunk = wrap ? end - cursor : requested;
        const auto skip = offset(), history = skip ? 16 - skip : 0;
        const auto need = positive(chunk - history);
        if (wrap) wrapped_adpcm(requested,chunk,need);
        else final_adpcm(requested,history,frames(need));
    }

    uint32_t dma(uint32_t cursor,uint32_t bytes) const {
        const auto state = mem.u32(filter+52);
        call(mem.u32(filter+48),cursor,bytes,state);
        cpu.r7 = cpu.r2;
        return cpu.r2;
    }

    void first_pcm(uint32_t samples,uint32_t bytes,uint32_t cursor) {
        uint32_t skipped = 0;
        if (int32_t(samples) > 0) {
            const auto source = dma(cursor,bytes);
            skipped = source & 7;
            list.load(source,mem.u16(output),bytes+skipped);
        }
        advance_output(skipped);
    }

    void wrapped_pcm(uint32_t requested,uint32_t chunk) {
        first_pcm(chunk,chunk*2,int32_t(chunk) > 0 ? address() : 0);
        const auto info = wave();
        const auto start = mem.u32(filter+28);
        const auto bytes = mem.u32(filter+28)*2;
        const auto data = mem.u32(info);
        position(start);
        seek(data + bytes);
        uint32_t destination = mem.s16(output);
        while (int32_t(chunk) < int32_t(requested)) {
            destination += chunk*2;
            consume_loop();
            requested -= chunk;
            chunk = shorter(requested,loop_length());
            const auto source = dma(address(),chunk*2);
            const auto skipped = source & 7;
            const auto aligned = (destination+7) & ~7u;
            list.load(source,aligned,chunk*2+skipped);
            if (skipped || destination != aligned) list.move(aligned+skipped,destination,chunk*2);
        }
        const auto cursor = sample(), stream = address();
        position(cursor + requested);
        cpu.r3 = extend(requested*2);
        seek(stream + requested*2);
    }

    void pull_pcm(uint32_t requested) {
        if (!requested) return;
        const auto cursor = sample(), limit = mem.u32(filter+32);
        if (limit < requested + cursor && mem.u32(filter+36)) {
            wrapped_pcm(requested,limit-cursor);
            return;
        }
        const auto info = wave(), stream = address();
        const auto data = mem.u32(info);
        const auto size = mem.u32(info+4);
        const auto bytes = requested*2;
        const auto overrun = shorter(positive(stream + bytes - data - size),bytes);
        if (int32_t(overrun) < int32_t(bytes)) {
            first_pcm(requested,bytes-overrun,stream);
            const auto next = sample() + requested;
            cpu.r3 = extend(address() + bytes);
            position(next);
            seek(cpu.r3);
        } else {
            cpu.r3 = extend(size);
            seek(stream + bytes);
        }
        if (overrun) {
            const auto destination = mem.s16(output) + positive(bytes-overrun);
            list.clear(destination,overrun);
            cpu.r3 = extend(silence);
        }
    }
};
} // namespace

void pull_legacy_adpcm_samples(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,88,48,9};
    SampleSource source{{mem,*ctx},uint32_t(ctx->r4),uint32_t(ctx->r5),frame.base,
                        {mem,mem.u32(frame.base+104)}};
    source.pull_adpcm(ctx->r6);
    ctx->r2 = extend(source.list.next);
}

void pull_legacy_pcm_samples(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,48,16,7};
    SampleSource source{{mem,*ctx},uint32_t(ctx->r4),uint32_t(ctx->r5),frame.base,
                        {mem,mem.u32(frame.base+64)}};
    source.pull_pcm(ctx->r6);
    ctx->r2 = extend(source.list.next);
}

void configure_sample_decoder(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,24,16,0};
    const uint32_t filter = ctx->r4, command = ctx->r5;
    ctx->r7 = ctx->r4;
    if (command == 4) {  // Reset the cursor and decoder history.
        ctx->r2 = extend(mem.u32(filter+40));
        mem.put32(filter+60,0);
        mem.put32(filter+64,1);
        mem.put32(filter+56,0);
        if (!ctx->r2) return;
        const auto base = mem.u32(ctx->r2);
        ctx->r3 = extend(mem.u32(filter+40));
        mem.put32(filter+68,base);
        ctx->r2 = mem.u8(ctx->r3+8);
        if (ctx->r2 <= 1) {
            ctx->r2 = extend(mem.u32(ctx->r3+12));
            if (ctx->r2) {
                ctx->r2 = extend(mem.u32(ctx->r2+8));
                mem.put32(filter+36,ctx->r2);
            }
        }
        return;
    }
    ctx->r2 = 5;
    if (command != 5) return;
    mem.put32(filter+40,ctx->r6);
    const auto base = mem.u32(ctx->r6);
    auto wave = mem.u32(filter+40);
    mem.put32(filter+56,0);
    mem.put32(filter+68,base);
    const auto type = mem.u8(wave+8);
    ctx->r3 = type;
    ctx->r2 = 1;
    if (type > 1) return;
    wave = mem.u32(filter+40);
    mem.put32(filter+4,type ? pcm_pull : adpcm_pull);
    if (!type) {
        // Drop incomplete compressed frames, then size the predictor book.
        mem.put32(wave+4,(mem.s32(wave+4)/9)*9);
        const auto book = mem.u32(mem.u32(filter+40)+16);
        const auto predictors = mem.u32(book+4);
        const auto order = mem.u32(book);
        wave = mem.u32(filter+40);
        ctx->r3 = extend(order*predictors*16);
        mem.put32(filter+44,ctx->r3);
    } else ctx->r3 = extend(wave);
    auto loop = mem.u32(wave+12);
    if (!loop) {
        mem.put32(filter+36,0);
        mem.put32(filter+32,0);
        mem.put32(filter+28,0);
        ctx->r2 = 0;
        return;
    }
    const auto start = mem.u32(loop);
    wave = mem.u32(filter+40);
    mem.put32(filter+28,start);
    loop = mem.u32(wave+12);
    ctx->r3 = extend(mem.u32(filter+40));
    mem.put32(filter+32,mem.u32(loop+4));
    loop = mem.u32(ctx->r3+12);
    if (!type) ctx->r3 = extend(mem.u32(filter+40));
    ctx->r2 = extend(mem.u32(loop+8));
    mem.put32(filter+36,ctx->r2);
    if (!type) {
        const auto history = mem.u32(ctx->r3+12);
        Calls{mem,*ctx}.call(revision(0x80075390,0x800753E0),history+12,mem.u32(filter+24),32);
    }
}

void decode_adpcm_block(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,56,16,8};
    const uint32_t compressed = mem.u32(frame.base+76);
    const auto flags = mem.u32(frame.base+80);
    const auto output = mem.u16(frame.base+74);
    const uint32_t filter = ctx->r5, samples = ctx->r6, bytes = ctx->r7;
    CommandList list{mem,uint32_t(ctx->r4)};
    unsigned skip = 0;
    if (int32_t(bytes) > 0) {
        const auto dma = mem.u32(filter+48);
        const auto cursor = mem.u32(filter+68);
        Calls{mem,*ctx}.call(dma,cursor,bytes,mem.u32(filter+52));
        skip = ctx->r2 & 7;
        list.load(ctx->r2,compressed,bytes+skip);
    }
    if (flags & 2) list.append(set_loop,mem.u32(filter+24) & physical);
    list.append(set_buffer | uint16_t(compressed+skip),halves(output,samples*2));
    mem.put32(list.next,adpcm | ((flags & 255) << 16));
    ctx->r3 = mem.u32(filter+20) & physical;
    mem.put32(list.next+4,ctx->r3);
    mem.put32(filter+64,0);
    ctx->r2 = extend(list.next+8);
}

void pull_audio_bus(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,64,32,6};
    const uint32_t bus = ctx->r4, output = ctx->r5, samples = ctx->r6, time = ctx->r7;
    CommandList list{mem,mem.u32(frame.base+80)};
    auto voices = mem.u32(bus+28);
    list.clear(0x6c0,samples*2);
    list.clear(0x800,samples*2);
    ctx->r3 = extend(samples*2);
    if (mem.s32(bus+20)>0) {
        int i = 0;
        do {
            const auto source = mem.u32(voices);
            mem.put32(frame.base+16,list.next);
            const auto voice = mem.u32(voices);
            voices += 4;
            Calls{mem,*ctx}.call(mem.u32(source+4),voice,output,samples,time);
            list.next = ctx->r2;
            ctx->r3 = ++i < mem.s32(bus+20);
        } while (ctx->r3);
    }
    ctx->r2 = extend(list.next);
}

} // namespace recovered
