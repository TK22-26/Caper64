#include "hud.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::hud;
constexpr Address displayHead = data(0x800C0264);
constexpr Address screenMode = data(0x800BAFB4);
constexpr Address fadeFrames = data(0x800B2DE4);
constexpr Address fadeAlpha = data(0x800BFB08);
constexpr Address fadeAccumulator = data(0x800B2F64);
constexpr Address meterMode = data(0x80086BCC);
constexpr Address meterPixels = data(0x80086BC8);
constexpr Address hideMeter = data(0x800BAF90);
constexpr Address forceHidden = data(0x800C1568);
constexpr Address font = data(0x800856A4);

void drawPulse(const Frame& frame) {
    const Word clock = frame.mem.u32(data(0x800C0270));
    const Word ramp = 8*(clock&15);
    const Word alpha = clock&16 ? 80+ramp : 200-ramp;
    constexpr Address face = data(0x80085E28), title = data(0x80093048);
    const Word width = frame.call(stringWidth,{face,title});
    const Word x = Word(int32_t(480-width)/2);
    frame.call(drawString,{face,x,128,title,240,240,240,alpha});
}

void advanceFade(const Frame& frame) {
    const auto mem = frame.mem;
    const Word frames = mem.u32(fadeFrames);
    if(frames) {
        const Word value = mem.u32(fadeAccumulator)+mem.u32(data(0x800BB038));
        mem.put32(fadeFrames,frames-1);
        mem.put32(fadeAccumulator,value);
        mem.put8(fadeAlpha,uint8_t(int32_t(value)/65536));
    }
    const Word alpha = mem.u8(fadeAlpha);
    if(alpha)
        frame.call(engine(0x800628D0),{0,0,480,240,mem.u8(data(0x800BAF80)),
                   mem.u8(data(0x800C0B42)),mem.u8(data(0x800BB10C)),alpha});
}

void command(Memory mem,Word opcode,Word value) {
    const Address p = mem.u32(displayHead);
    mem.put32(displayHead,p+8);
    mem.put32(p,opcode);
    mem.put32(p+4,value);
}

void drawHudActors(const Frame& frame,Address target) {
    const auto mem = frame.mem;
    constexpr Address lights = data(0x800849E8), actors = data(0x80094808);
    constexpr Word fog = 0x3200CF00, paleGray = 0xE0E0E0FF;
    command(mem,0xDB080000,fog);
    frame.call(cameraSetup,{data(0x800B32B8),target,0,fog});
    frame.call(setLights,{lights,lights+8,2});
    command(mem,0xFB000000,paleGray);
    frame.call(engine(0x80055AE0),{actors,paleGray});
    frame.call(collectActors,{actors});
    frame.call(drawOpaque);
    frame.call(engine(0x8005CDDC));
    frame.call(finishActors);

    const Word red = mem.u8(data(0x800C1570)), blue = mem.u8(data(0x800BB051));
    const Word green = mem.u8(data(0x800BAF8C));
    command(mem,0xFB000000,(red<<24)|(green<<16)|(blue<<8)|255);
    frame.call(cameraSetup,{data(0x800BFD50),target,0,blue<<8});
}

enum class Meter : Word { normal, fading, hidden };

void updateMeterVisibility(Memory mem) {
    const auto set = [&](Meter next) { mem.put32(meterMode,Word(next)); };
    switch(Meter(mem.u32(meterMode))) {
    case Meter::normal:
        if(mem.u32(hideMeter))
            set(mem.u32(forceHidden) ? Meter::hidden : Meter::fading);
        else if(mem.u32(screenMode)==3)
            set(Meter::hidden);
        break;
    case Meter::fading:
        if(mem.u32(hideMeter)) {
            if(mem.u32(forceHidden)) set(Meter::hidden);
        } else if(!mem.u8(fadeAlpha) && !mem.u32(fadeFrames)) {
            set(Meter::normal);
        }
        break;
    case Meter::hidden:
        if(!mem.u32(hideMeter) && mem.u32(screenMode)!=3) set(Meter::fading);
        break;
    }
}

struct PulseChannel {
    Address value,step,lower,upper;

    // The direction reverses after crossing a bound. Values intentionally
    // wrap at byte precision. Lower courage makes the pulse move faster.
    void advance(Memory mem) const {
        const int delta = mem.s8(step);
        if(!delta) return;
        const Word current = mem.u8(value);
        if(current>mem.u8(upper)) mem.put8(step,uint8_t(delta<0 ? delta : -delta));
        if(current<mem.u8(lower)) {
            const int direction = mem.s8(step);
            mem.put8(step,uint8_t(direction<0 ? -direction : direction));
        }
        const Word courage = mem.u32(world::courage);
        const Word factor = Word(int32_t(16-2*courage)>>1);
        mem.put8(value,uint8_t(current+factor*Word(mem.s8(step))));
    }
};
constexpr PulseChannel pulse[] = {
    {data(0x800BAF9C),data(0x800BAFC4),data(0x800C0B40),data(0x800BBA0C)},
    {data(0x800BB9B5),data(0x800BB9BC),data(0x800B3338),data(0x800C0DB8)},
    {data(0x800C0DA8),data(0x800C0D8C),data(0x800BAF5C),data(0x800B3150)},
    {data(0x800B5812),data(0x800BFB24),data(0x800BB050),data(0x800C0861)}
};

void drawMeter(const Frame& frame) {
    const auto mem = frame.mem;
    updateMeterVisibility(mem);
    const Word target = 8*mem.u32(world::courage);
    const Word width = mem.u32(meterPixels);
    if(width!=target) mem.put32(meterPixels,width<target ? width+1 : width-1);
    for(const auto& channel:pulse) channel.advance(mem);

    const Word pixels = mem.u32(meterPixels);
    const auto mode = Meter(mem.u32(meterMode));
    const Address bounds = frame.sp+0x30;
    mem.put16(bounds,38);
    mem.put16(bounds+2,83);
    mem.put16(bounds+6,4);
    mem.put16(bounds+4,uint16_t(pixels+1));
    if(mode!=Meter::normal && mode!=Meter::fading) return;

    const bool fading = mode==Meter::fading;
    const auto alpha = [&](Address natural) -> Word {
        return fading ? 255-mem.u8(fadeAlpha) : mem.u8(natural);
    };
    const Word opacity = fading ? 255-mem.u8(fadeAlpha) : 255;
    const Word value = mem.u32(world::courage);
    const Address face = mem.u32(data(0x80094850)+4*value);
    sprite(frame,face,34,16,{255,255,255,opacity},Word(fading));
    frame.call(fillRectangle,{bounds,mem.u8(pulse[0].value),mem.u8(pulse[1].value),
                              mem.u8(pulse[2].value),alpha(pulse[3].value)});
    const Address border = mem.u32(data(0x80094848));
    sprite(frame,border,34,80,{mem.u8(data(0x800B58F4)),mem.u8(data(0x800C08F8)),
           mem.u8(data(0x800C0860)),alpha(data(0x800C0650))},Word(fading));
}

void drawCountdown(const Frame& frame) {
    const auto center = [&](Address text,Word y) {
        const Word width = frame.call(stringWidth,{font,text});
        frame.call(drawString,{font,(480-width)/2,y,text,196,196,196,255});
    };
    if(frame.mem.u32(data(0x800BAF18))) center(data(0x80093054),110);
    const Word seconds = Word(frame.mem.s32(data(0x800BB9B0))/30);
    const Address number = frame.sp+0x38;
    frame.cpu.r3 = extend(0x88888889); // compiler's signed division multiplier
    frame.call(engine(0x800764D0),{number,data(0x80093060),seconds});
    center(number,35);
}
} // namespace

void draw_game_hud(uint8_t* ram,recomp_context* ctx) {
    const bool pulseVisible = Memory{ram,__func__}.u32(data(0x800BB468))!=0;
    Frame frame(ram,ctx,__func__,0x98,0x78,{Frame::s3,Frame::ra,Frame::s5,Frame::s4,
                                          Frame::s2,Frame::s1,Frame::s0});
    const Address target = Word(ctx->r4);
    if(pulseVisible) drawPulse(frame);
    advanceFade(frame);
    drawHudActors(frame,target);
    drawMeter(frame);

    const Word mode = frame.mem.u32(screenMode);
    ctx->r3 = extend(mode);
    ctx->r2 = extend((mode<5 ? data(0x80093068) : 0)+4*mode);
    switch(mode) {
    case 1: drawCountdown(frame); break;
    case 2: drawHint(frame); break;
    case 3: drawDialoguePage(frame); break;
    }
}

void draw_game_frame(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s2,Frame::ra,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    if(!mem.u32(world::activeCamera)) { ctx->r2=0; return; }
    const Address target = Word(ctx->r4), lights = data(0x80084970);
    frame.call(cameraSetup,{world::projection,target,0});
    frame.call(setLights,{lights,lights+8,mem.u32(data(0x800BB978))});
    frame.call(collectActors,{mem.u32(world::activeCamera)});
    const Address layer = mem.u32(data(0x800B2DE0));
    ctx->r4 = extend(layer);
    if(layer) frame.call(0x8003B6D8,{layer,world::projection});
    frame.call(drawOpaque);
    frame.call(engine(0x8005CC7C));
    const Word result = frame.call(finishActors);
    frame.call(0x8003C10C,{target});
    ctx->r2 = extend(result);
}
namespace {
void setCouragePulse(const Frame& frame,bool boosted) {
    const auto mem=frame.mem;
    mem.put32(data(0x800B2F88),boosted);
    if(boosted) mem.put32(world::courage,7);
    // Normal mode pulses red. The boost fills the meter and changes the
    // active channel to blue until the scripted effect ends.
    const unsigned active = boosted ? 2 : 0;
    for(unsigned i=0; i<4; ++i) {
        const auto& channel=pulse[i];
        const bool selected=i==active;
        mem.put8(channel.lower,selected ? 128 : 0);
        mem.put8(channel.upper,selected ? 224 : 0);
        mem.put8(channel.value,selected ? 129 : i==3 ? 255 : 0);
        mem.put8(channel.step,selected ? 2 : 0);
    }
    frame.call(entry::playSound,{0,boosted ? 0x76u : 0x7Du,0,4096});
}
} // namespace

void begin_courage_boost(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    setCouragePulse(frame,true);
}

void end_courage_boost(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    setCouragePulse(frame,false);
}
} // namespace recovered
