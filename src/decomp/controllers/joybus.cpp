#include "bridge.hpp"

namespace recovered {
namespace {
// The accumulator is deliberately left full width. The SDK masks its public
// result but its internal state also survives in the second result register.
uint32_t shift_crc(uint32_t crc, bool bit, uint32_t carry, uint32_t polynomial) {
    const uint32_t shifted = (crc << 1) | uint32_t(bit);
    return (shifted & carry) ? shifted ^ polynomial : shifted;
}
constexpr auto ports=revision(0x800bafb8,0x800bb018);
constexpr auto packets=revision(0x800c0d30,0x800c0d90);
constexpr auto padPackets=revision(0x800b3250,0x800b32b0);
constexpr auto command=revision(0x800bb9b4,0x800bba14);

// Wire format is an eight-byte PIF packet. The SDK copies it through paired
// unaligned operations. Preserve that access pattern for interrupt polling.
uint32_t copy_packet(Memory mem,uint32_t src,uint32_t dst) {
    auto read=[&](uint32_t at) {
        const auto word=do_lwl(mem.ram,0,0,extend(at));
        return do_lwr(mem.ram,word,3,extend(at));
    };
    const auto first=read(src);
    const auto second=read(src+4);
    auto write=[&](uint32_t at,gpr word) {
        do_swl(mem.ram,0,extend(at),word);
        do_swr(mem.ram,3,extend(at),word);
    };
    write(dst,first);
    write(dst+4,second);
    return uint32_t(second);
}
} // namespace

void pak_address_crc(uint8_t*,recomp_context* c) {
    uint32_t crc=0;
    for (uint32_t mask=0x400;mask;mask>>=1)
        crc=shift_crc(crc,c->r4&mask,0x20,0x15);
    for (int i=0;i<5;++i) crc=shift_crc(crc,false,0x20,0x15);
    c->r3=extend(crc);
    c->r2=crc&31;
}

void pak_page_crc(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    uint32_t crc=0;
    for (uint32_t i=0;i<32;++i) {
        const auto byte=mem.u8(uint32_t(c->r4)+i);
        for (uint32_t mask=0x80;mask;mask>>=1)
            crc=shift_crc(crc,byte&mask,0x100,0x85);
    }
    for (int i=0;i<8;++i) crc=shift_crc(crc,false,0x100,0x85);
    c->r3=extend(crc);
    c->r2=crc&255;
}

void prepare_controller_query(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t scratch=uint32_t(c->r29)-16;
    const uint8_t query=c->r4;
    const uint8_t count=mem.u8(ports);
    mem.put32(packets+60,1);
    mem.put8(scratch+1,1);
    mem.put8(command,query);
    mem.put8(scratch,0xff);
    mem.put8(scratch+2,3);
    mem.put8(scratch+3,query);
    for (unsigned i=4;i<8;++i) mem.put8(scratch+i,0xff);
    uint32_t cursor=packets;
    c->r3=0xff;
    if (count) {
        unsigned port=0;
        do {
            c->r3=extend(copy_packet(mem,scratch,cursor));
            cursor+=8;
            ++port;
        } while (port<mem.u8(ports));
    }
    mem.put8(cursor,0xfe);
    c->r2=0xfe;
}

static void parse_status(uint8_t* ram,recomp_context* c,uint32_t source) {
    Memory mem{ram,__func__};
    const uint32_t scratch=uint32_t(c->r29)-16;
    uint8_t present=0;
    c->r2=0;
    if (mem.u8(ports)) {
        unsigned port=0;
        do {
            const auto status=uint32_t(c->r5)+4*port;
            c->r3=extend(copy_packet(mem,source+8*port,scratch));
            const auto error=(mem.u8(scratch+2)&0xc0)>>4;
            mem.put8(status+3,error);
            if (!error) {
                const uint16_t high=mem.u8(scratch+5);
                const uint16_t low=mem.u8(scratch+4);
                mem.put16(status,(high<<8)|low);
                c->r3=mem.u8(scratch+6);
                mem.put8(status+2,c->r3);
                present|=1u<<(port&31);
            }
            ++port;
        } while (port<mem.u8(ports));
    }
    mem.put8(c->r4,present);
}

void parse_controller_reply(uint8_t* ram,recomp_context* c) { parse_status(ram,c,packets); }
void parse_pad_status(uint8_t* ram,recomp_context* c) { parse_status(ram,c,padPackets); }

void parse_pad_input(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t scratch=uint32_t(c->r29)-16;
    c->r2=0;
    if (!mem.u8(ports)) return;
    unsigned port=0;
    do {
        const uint32_t sample=uint32_t(c->r4)+6*port;
        c->r3=extend(copy_packet(mem,padPackets+8*port,scratch));
        const uint8_t error=(mem.u8(scratch+2)&0xc0)>>4;
        mem.put8(sample+4,error);
        if (!error) {
            mem.put16(sample,mem.u16(scratch+4));
            mem.put8(sample+2,mem.u8(scratch+6));
            mem.put8(sample+3,mem.u8(scratch+7));
        }
        ++port;
    } while (port<mem.u8(ports));
}

static void build_packets(uint8_t* ram,recomp_context* c,bool sample) {
    Memory mem{ram,__func__};
    const uint32_t scratch=uint32_t(c->r29)-16;
    for (int offset=56;offset>=0;offset-=4) mem.put32(padPackets+offset,0);
    const auto count=mem.u8(ports);
    mem.put32(padPackets+60,1);
    if (sample) {
        mem.put8(scratch,0xff); mem.put8(scratch+2,4);
        mem.put16(scratch+4,0xffff);
        mem.put8(scratch+1,1); mem.put8(scratch+3,1);
        mem.put8(scratch+6,0xff); mem.put8(scratch+7,0xff);
        c->r3=1;
    } else {
        mem.put8(scratch+1,1); mem.put8(scratch,0xff);
        mem.put8(scratch+2,3); mem.put8(scratch+3,c->r4);
        for (unsigned i=4;i<8;i++) mem.put8(scratch+i,0xff);
        c->r3=0xff;
    }
    uint32_t cursor=padPackets;
    if (count) {
        unsigned port=0;
        do {
            c->r3=extend(copy_packet(mem,scratch,cursor));
            cursor+=8;
            ++port;
        } while (port<mem.u8(ports));
    }
    mem.put8(cursor,0xfe);
    c->r2=0xfe;
}
void build_pad_query(uint8_t* ram,recomp_context* c) { build_packets(ram,c,false); }
void build_pad_read(uint8_t* ram,recomp_context* c) { build_packets(ram,c,true); }

void read_pad_status(uint8_t* ram,recomp_context* c) {
    Memory mem{ram,__func__};
    const uint32_t frame=uint32_t(c->r29)-32;
    c->r29=extend(frame);
    mem.put32(frame+24,c->r31);
    c->r5=extend(c->r4); c->r4=extend(frame+16);
    invoke(revision(0x80075fbc,0x8007600c),ram,c);
    c->r31=extend(mem.u32(frame+24));
    c->r29=extend(frame+32);
}

// The serial bus is shared by pad polling and Controller Pak traffic.
// Skip sending the command again when the last command was already read.
static void serial_request(uint8_t* ram,recomp_context* c,bool configure,bool query=false) {
    Memory mem{ram,__func__};
    const uint32_t frame=uint32_t(c->r29)-24;
    c->r29=extend(frame);
    mem.put32(frame+16,c->r16);
    mem.put32(frame+20,c->r31);
    c->r16=extend(c->r4);
    invoke(revision(0x800777a4,0x800777f4),ram,c);
    if (configure) {
        const uint8_t requested=c->r16;
        mem.put8(ports,requested>4 ? 4 : requested);
        mem.put8(command,0xfe);
        c->r2=0xfe;
    } else {
        constexpr auto transfer=revision(0x800776a0,0x800776f0);
        const uint32_t opcode=query?0:1;
        const uint32_t last=mem.u8(command);
        if (query) c->r2=last;
        else { c->r3=last; c->r2=1; }
        if (last!=opcode) {
            if (query) {
                c->r4=0;
                invoke(revision(0x80076070,0x800760c0),ram,c);
            } else invoke(revision(0x80075d64,0x80075db4),ram,c);
            c->r4=1; c->r5=extend(padPackets);
            invoke(transfer,ram,c);
            c->r4=c->r16; c->r5=0; c->r6=1;
            invoke(revision(0x800766d0,0x80076720),ram,c);
        }
        c->r4=0; c->r5=extend(padPackets);
        invoke(transfer,ram,c);
        if (!query) c->r3=1;
        mem.put8(command,opcode);
        c->r16=extend(c->r2);
    }
    invoke(revision(0x80077810,0x80077860),ram,c);
    c->r2=configure ? 0 : c->r16;
    c->r31=extend(mem.u32(frame+20));
    c->r16=extend(mem.u32(frame+16));
    c->r29=extend(frame+24);
}
void set_pad_count(uint8_t* ram,recomp_context* c) { serial_request(ram,c,true); }
void request_pad_query(uint8_t* ram,recomp_context* c) { serial_request(ram,c,false,true); }
void request_pad_read(uint8_t* ram,recomp_context* c) { serial_request(ram,c,false); }
} // namespace recovered
