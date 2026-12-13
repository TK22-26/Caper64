#include "pfs.hpp"

namespace recovered {
using namespace pfs;
namespace {
constexpr Address cached_channel=cached_bank-4;
constexpr Address cached_table=revision(0x800C0668,0x800C06C8);
constexpr Address last_channel=revision(0x80091B50,0x80091BB0);

Address prepare_request(Frame& f,uint32_t channel,bool write) {
    auto& m=f.mem;
    const auto command=write ? 3 : 2;
    if (m.u8(last_command)==command && m.u32(last_channel)==channel)
        return packets+channel;
    m.put8(last_command,uint8_t(command));
    m.put32(last_channel,channel);
    Address out=packets;
    for (int i=0;i<int32_t(channel);++i) m.put8(out++,0);
    f.cpu.r3=int32_t(channel)>0 ? channel : 0;
    m.put32(packets+60,1);
    if (write) {
        m.put8(out,0xff);
        m.put8(out+2,1);
        m.put8(out+1,35);
    } else {
        m.put8(out+1,3);
        m.put8(out,0xff);
        m.put8(out+2,33);
    }
    m.put8(out+3,uint8_t(command));
    m.put8(out+38,0xff);
    m.put8(out+39,0xfe);
    return out;
}

void transfer_block(Frame& f,bool write) {
    const Address queue=uint32_t(f.cpu.r4), buffer=uint32_t(f.cpu.r7);
    const auto channel=uint32_t(f.cpu.r5), block=uint32_t(f.cpu.r6);
    const auto index=uint16_t(block);
    const Address upper=f.sp+(write ? 20 : 28);
    if (write) {
        const auto force=f.mem.u32(f.sp+88);
        f.cpu.r4=index;
        f.cpu.r3=index<7;
        // ID blocks may only be replaced by an explicit forced write.
        if (force!=1 && index>0 && index<7) {f.cpu.r2=0; return;}
    } else {
        f.mem.put32(f.sp+20,buffer);
    }
    f.call(serial_acquire);
    f.mem.put32(upper,block<<5);
    uint32_t result=0;
    for (int attempt=0;attempt<4;++attempt) {
        const Address command=prepare_request(f,channel,write);
        const Address payload=command+6;
        f.mem.put8(command+4,uint8_t(index>>3));
        const auto address_check=f.call(address_crc,index);
        f.mem.put8(command+5,uint8_t(address_check|f.mem.u32(upper)));
        if (write) f.call(copy_bytes,buffer,payload,32);

        f.call(serial_start,1,packets);
        uint32_t checksum=write ? f.call(data_crc,buffer) : 0;
        f.call(receive,queue,0,1);
        f.call(serial_start,0,packets);
        f.call(receive,queue,0,1);
        if (f.mem.u8(command+2)&0xc0) {
            result=1;
            break;
        }
        if (!write) checksum=f.call(data_crc,payload);
        const auto response=f.mem.u8(command+38);
        f.cpu.r3=response;
        f.cpu.r4=extend(queue);
        if (uint8_t(checksum)==response) {
            if (!write) f.call(copy_bytes,payload,f.mem.u32(f.sp+20),32);
            result=0;
            break;
        }
        // CRC mismatch: retry only when the accessory still reports ready.
        result=f.call(check_status,queue,channel);
        if (result) break;
        result=transfer_error;
    }
    f.call(serial_release);
    f.cpu.r2=extend(result);
}

uint32_t table_checksum(Memory m,Address table,uint32_t first) {
    uint32_t sum=0;
    for (int i=0;i<int32_t(256-2*first);++i) sum+=m.u8(table+2*first+i);
    return sum;
}

uint32_t load_or_store(Session& f,Address table,uint8_t mode,uint8_t bank) {
    auto& m=f.mem;
    if (!mode) {
        f.cpu.r3=m.u8(cached_bank);
        if (bank==f.cpu.r3) {
            f.cpu.r3=extend(f.channel());
            if (uint32_t(f.cpu.r3)==m.u32(cached_channel)) {
                f.call(copy_bytes,cached_table,table,256);
                return 0;
            }
        }
    }
    if (m.u8(f.handle+0x65)) {
        f.cpu.r3=extend(f.select(0));
        if (f.cpu.r3) return uint32_t(f.cpu.r3);
    }
    const auto first=bank ? 1u : m.u32(f.handle+0x60);
    f.cpu.r3=mode;
    if (mode==1) {
        const auto sum=table_checksum(m,table,first);
        f.cpu.r3=extend(sum);
        m.put8(table+1,uint8_t(sum));
    }
    auto block=[&](uint32_t which,unsigned i) {
        return uint16_t(m.u32(f.handle+which)+bank*8+i);
    };
    constexpr uint32_t primary=0x54, mirror=0x58;
    for (unsigned i=0;i<8;++i) {
        const auto dst=table+32*i;
        uint32_t error;
        if (mode==1) {
            // This SDK uses the mirror's result for the pair.
            f.write(block(primary,i),dst);
            error=f.write(block(mirror,i),dst);
        } else {
            error=f.read(block(primary,i),dst);
        }
        f.cpu.r3=extend(error);
        if (error) return error;
    }

    if (!mode) {
        const auto sum=table_checksum(m,table,first);
        f.cpu.r7=extend(sum);
        f.cpu.r3=m.u8(table+1);
        if (uint8_t(sum)!=f.cpu.r3) {
            // Recover a corrupt primary table from the backup. The checksum
            // decides whether this copy can be used to repair the primary.
            for (unsigned i=0;i<8;++i) {
                f.read(block(mirror,i),table+32*i);
                f.cpu.r3=128;
            }
            const auto backup=table_checksum(m,table,first);
            f.cpu.r3=m.u8(table+1);
            if (uint8_t(backup)!=f.cpu.r3) return 3;
            for (unsigned i=0;i<8;++i) f.write(block(primary,i),table+32*i);
        }
    }
    m.put8(cached_bank,bank);
    f.call(copy_bytes,table,cached_table,256);
    const auto channel=f.channel();
    f.cpu.r3=extend(channel);
    m.put32(cached_channel,channel);
    return 0;
}
} // namespace

void pfs_access_inode(uint8_t* ram,recomp_context* ctx) {
    Session f{ram,ctx,__func__,80,40,9};
    ctx->r2=extend(load_or_store(f,uint32_t(ctx->r5),uint8_t(ctx->r6),uint8_t(ctx->r7)));
}

void pfs_read_block(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,80,40,9};
    transfer_block(f,false);
}

void pfs_write_block(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,72,32,9};
    transfer_block(f,true);
}
} // namespace recovered
