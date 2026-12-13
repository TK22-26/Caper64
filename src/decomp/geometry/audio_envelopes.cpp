#include "audio_filter.h"

namespace recovered {
using namespace audio;
namespace {

struct Envelope : Calls {
    uint32_t filter, stack;

    static constexpr unsigned left = 0, right = 1;
    static constexpr unsigned pan = 24, volume = 26, dry = 32, wet = 34;
    static constexpr unsigned elapsed = 48, duration = 52, initialize = 56;
    static constexpr unsigned head = 60, tail = 64, playing = 72;
    uint32_t level(unsigned channel) const { return filter+28+channel*2; }
    uint32_t fraction(unsigned channel) const { return filter+36+channel*6; }
    uint32_t rate(unsigned channel) const { return fraction(channel)+2; }
    uint32_t target(unsigned channel) const { return fraction(channel)+4; }
    uint32_t word(unsigned field) const { return mem.u32(filter+field); }
    uint32_t event() const { return word(head); }

    static unsigned gain_index(int position,unsigned channel) {
        return channel == left ? position : 127u-position;
    }
    int16_t mix(int16_t amplitude,int position,unsigned channel) const {
        const auto gain = mem.s16(pan_table + 2*gain_index(position,channel));
        return int16_t((amplitude * gain) >> 15);
    }
    void set_effect(uint32_t address,bool byte) const {
        for (auto channel : {left,right}) {
            const auto knob = byte ? mem.u8(address) : mem.u32(address);
            const auto gain = mem.u16(pan_table + 2*gain_index(knob,channel));
            mem.put16(filter+(channel==left ? dry : wet),gain);
        }
    }
    void set_levels(bool store_targets) const {
        const auto position = mem.s16(filter+pan);
        const auto amplitude = mem.s16(filter+volume);
        const auto l = mix(amplitude,position,left);
        const auto other = mem.s16(filter+pan);
        mem.put16(store_targets ? target(left) : level(left),l);
        const auto r = mix(mem.s16(filter+volume),other,right);
        if (store_targets) {
            const auto limit = word(duration);
            mem.put16(target(right),r);
            const auto lvalue = mem.u16(target(left));
            cpu.r4 = mem.u16(target(right));
            mem.put32(filter+elapsed,limit);
            mem.put16(level(left),lvalue);
            mem.put16(level(right),cpu.r4);
        } else mem.put16(level(right),r);
    }

    void calculate_rate(unsigned channel) const {
        const auto position = mem.s16(filter+pan);
        const auto amplitude = mem.s16(filter+volume);
        if (channel == left) mem.put32(filter+initialize,0);
        else mem.put16(rate(left),cpu.r2);
        const auto destination = mix(amplitude,position,channel);
        const auto current = mem.s16(level(channel));
        const auto length = word(duration);
        cpu.f12.d = current;
        cpu.f14.d = destination;
        mem.put16(target(channel),destination);
        mem.put32(stack+16,length);
        mem.put32(stack+20,fraction(channel));
        call(envelope_rate,length);
    }

    void render(CommandList& list,uint32_t input,uint32_t output,unsigned samples) const {
        const auto state = word(playing);
        const auto source = mem.u32(filter);
        cpu.r3 = samples == 0;
        if (state != 1 || !samples) return;
        mem.put32(stack+16,list.next);
        const auto pull = mem.u32(source+4);
        call(pull,source,input,samples,mem.u32(stack+72));
        list.next = cpu.r2;
        // The first command routes dry left. The auxiliary command supplies
        // dry right and both effect sends, all in the same sample interval.
        mem.put32(list.next,set_buffer | mem.u16(input));
        mem.put32(list.next+4,halves(mem.s16(output)+0x440,2*samples));
        list.next += 8;
        mem.put32(list.next,set_buffer | 0x80000 | uint16_t(mem.s16(output)+0x580));
        const auto offset = mem.s16(output);
        mem.put32(list.next+4,halves(offset+0x6c0,offset+0x800));
        list.next += 8;

        const bool reset = word(initialize) != 0;
        if (reset) {
            calculate_rate(left);
            calculate_rate(right);
            const auto l = mem.u16(level(left));
            mem.put16(rate(right),cpu.r2);
            list.append(set_volume | 0x60000 | l,0);
            list.append(set_volume | 0x40000 | mem.u16(level(right)),0);
            for (auto channel : {left,right}) {
                mem.put32(list.next,set_volume | (channel==left ? 0x20000 : 0) | mem.u16(target(channel)));
                const auto high = mem.u16(rate(channel));
                mem.put32(list.next+4,halves(high,mem.u16(fraction(channel))));
                list.next += 8;
            }
            mem.put32(list.next,set_volume | 0x80000 | mem.u16(filter+dry));
            mem.put32(list.next+4,mem.u16(filter+wet));
            list.next += 8;
        }
        mem.put32(list.next,mixer | (reset ? 0x90000 : 0x80000));
        call(revision(0x80076190,0x800761E0),word(20));
        mem.put32(list.next+4,cpu.r2);
        list.next += 8;
        mem.put16(input,mem.u16(input)+2*samples);
        cpu.r3 = extend(word(elapsed)+samples);
        mem.put32(filter+elapsed,cpu.r3);
    }
};

struct EnvelopeTimeline : Envelope {
    uint32_t time, remaining, commands;

    void flush(uint32_t samples) {
        mem.put32(stack+16,time);
        mem.put32(stack+20,commands);
        call(envelope_pull,filter,stack+24,stack+26,samples);
        commands = cpu.r2;
    }

    void configure(uint32_t command,uint32_t value) const {
        call(word(8),filter,command,value);
    }

    static int16_t squared_gain(uint32_t gain) {
        return int16_t(int32_t(gain*gain) >> 15);
    }

    void start(bool with_parameters) const {
        const auto control = event();
        if (mem.s16(control+10)) configure(8,0);
        const auto sample = mem.u32(control+(with_parameters ? 24 : 12));
        configure(5,sample);
        configure(9,0);
        if (!with_parameters) return;
        mem.put32(filter+initialize,1);
        mem.put32(filter+elapsed,0);
        mem.put32(filter+duration,mem.u32(control+20));
        mem.put16(filter+volume,squared_gain(mem.s16(control+16)));
        mem.put16(filter+pan,mem.u8(control+18));
        set_effect(control+19,true);
        if (mem.u32(control+20)) {
            mem.put16(level(left),1);
            mem.put16(level(right),1);
        } else set_levels(false);
        if (const auto source = mem.u32(filter)) {
            const auto pitch = mem.u32(control+12);
            call(mem.u32(source+8),source,7,pitch);
        }
    }

    void interpolate(unsigned channel,uint32_t cursor) const {
        const auto whole = mem.s16(rate(channel));
        const auto initial = mem.s16(level(channel));
        const auto part = mem.u16(fraction(channel));
        cpu.f12.fl = float(initial);
        call(revision(0x8007411C,0x8007416C),cpu.r4,cursor,whole,part);
    }

    void adjust(uint32_t segment) {
        flush(segment);
        const auto cursor = word(elapsed);
        if (int32_t(cursor) >= int32_t(word(duration))) set_levels(true);
        else {
            interpolate(left,cursor);
            const auto next = word(elapsed);
            const auto whole = mem.s16(rate(right));
            const auto part = mem.u16(fraction(right));
            const auto initial = mem.s16(level(right));
            const auto left_gain = truncate_word(cpu.f0.fl);
            cpu.f12.fl = float(initial);
            mem.put16(level(left),left_gain);
            call(revision(0x8007411C,0x8007416C),cpu.r4,next,whole,part);
            mem.put16(level(right),truncate_word(cpu.f0.fl));
        }
        for (auto channel : {left,right}) {
            if (!mem.u16(level(channel))) mem.put16(level(channel),1);
        }
        const auto control = event();
        if (mem.s16(control+8) == 12) mem.put16(filter+pan,mem.u32(control+12));
        if (mem.s16(event()+8) == 11) {
            const auto node = event();
            mem.put32(filter+elapsed,0);
            const auto gain = mem.u32(node+12);
            const auto next = event();
            mem.put16(filter+volume,squared_gain(gain));
            mem.put32(filter+duration,mem.u32(next+16));
        }
        const auto effect = event();
        if (mem.s16(effect+8) == 16) {
            const auto knob = mem.u32(effect+12);
            const auto next = event();
            mem.put16(filter+dry,mem.u16(pan_table+2*knob));
            const auto other = mem.u32(next+12);
            mem.put16(filter+wet,mem.u16(pan_table+2*(127-other)));
        }
        mem.put32(filter+initialize,1);
    }

    void apply(int command,uint32_t segment) {
        switch (command) {
        case 0: {
            const auto control = event();
            const auto driver = mem.u32(revision(0x80090920,0x80090980));
            mem.put32(mem.u32(control+12)+216,0);
            call(revision(0x800758E4,0x80075934),driver,mem.u32(control+12));
            break;
        }
        case 11: case 12: case 16: adjust(segment); break;
        case 13: start(true); break;
        case 14: start(false); break;
        case 15:
            flush(segment);
            configure(4,0);
            break;
        default: {
            flush(segment);
            const auto control = event();
            const auto parameter = mem.s16(control+8);
            configure(parameter,mem.u32(control+12));
            break;
        }
        }
    }

    void run() {
        mem.put32(stack+36,time);
        mem.put16(stack+26,0);
        mem.put16(stack+24,0);
        if (event()) {
            do {
                const auto control = event();
                const auto cursor = mem.u32(stack+36);
                const auto when = mem.u32(control+4);
                const auto segment = when - cursor;
                mem.put32(stack+36,when);
                if (int32_t(remaining) < int32_t(segment)) break;
                apply(mem.s16(control+8),segment);
                const auto completed = event();
                remaining -= segment;
                const auto output = mem.u16(stack+26);
                const auto next = mem.u32(completed);
                mem.put16(stack+26,output+2*segment);
                mem.put32(filter+head,next);
                if (!next) mem.put32(filter+tail,0);
                call(revision(0x80075878,0x800758C8),completed,completed);
            } while (event());
        }
        flush(remaining);
        const auto processed = word(elapsed);
        const auto limit = word(duration);
        cpu.r3 = int32_t(limit) < int32_t(processed);
        if (cpu.r3) mem.put32(filter+elapsed,limit);
        cpu.r2 = extend(commands);
    }
};
} // namespace

void pull_legacy_envelope(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,80,40,9};
    EnvelopeTimeline timeline{{{mem,*ctx},uint32_t(ctx->r4),frame.base},
                              uint32_t(ctx->r7),uint32_t(ctx->r6),mem.u32(frame.base+96)};
    timeline.run();
}

void configure_legacy_envelope(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,24,16,0};
    const uint32_t filter = ctx->r4, command = ctx->r5;
    ctx->r3 = ctx->r4;
    if (command == 1) mem.put32(filter,ctx->r6);
    else if (command == 3) {
        const auto tail = mem.u32(filter+Envelope::tail);
        mem.put32(tail ? tail : filter+Envelope::head,ctx->r6);
        mem.put32(filter+Envelope::tail,ctx->r6);
    } else {
        const auto source = mem.u32(filter);
        if (command == 4 || command == 9) {
            ctx->r3 = extend(source);
            if (command == 4) {
                mem.put32(filter+Envelope::initialize,1);
                mem.put32(filter+Envelope::playing,0);
                mem.put16(filter+Envelope::volume,1);
            } else mem.put32(filter+Envelope::playing,1);
        }
        if (source) Calls{mem,*ctx}.call(mem.u32(source+8),source);
    }
    ctx->r2 = 0;
}

void mix_legacy_envelope(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,56,32,5};
    CommandList commands{mem,mem.u32(frame.base+76)};
    Envelope envelope{{mem,*ctx},uint32_t(ctx->r4),frame.base};
    envelope.render(commands,ctx->r5,ctx->r6,ctx->r7);
    ctx->r2 = extend(commands.next);
}

} // namespace recovered
