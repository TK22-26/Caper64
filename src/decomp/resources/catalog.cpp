#include "catalog.hpp"

namespace recovered {
using namespace resources;

void resource_open_catalog(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,64,32,7};
    const auto m = f.mem;
    const Address catalog = uint32_t(ctx->r4);
    const uint32_t primary = uint32_t(ctx->r5), length = uint32_t(ctx->r6);
    const uint32_t secondary = uint32_t(ctx->r7);
    f.call(entry::rom_copy,primary,catalog,32);

    // Metadata occupies the tail of the primary ROM bank. It starts with
    // three hash tables, then the records and their name strings.
    const uint32_t offset = m.u32(catalog+4);
    const uint32_t size = length-offset;
    const Address metadata = f.call(entry::allocate,size);
    ctx->r5 = extend(metadata);
    if (!metadata) return;
    f.call(entry::rom_copy,primary+m.u32(catalog+4),metadata,size);

    m.put32(catalog+4,metadata);
    const Address base = m.u32(catalog+4);
    m.put32(catalog+0x10,primary);
    m.put32(catalog+0x14,secondary);
    m.put32(catalog+8,base+Table::stride);
    m.put32(catalog+12,base+2*Table::stride);
    std::array<Address,3> records;
    for (Bank bank : banks) {
        const auto i = unsigned(bank);
        const Address table = base + Table::stride*i;
        m.put32(table,base + (m.u32(table)-offset));
        records[i] = m.u32(table);
    }
    m.put32(catalog+0x1c,records[unsigned(Bank::commands)]);
    m.put32(catalog+0x18,records[unsigned(Bank::secondary)]);

    // File-relative names become guest addresses. Keep payload offsets
    // relative to their original ROM banks until the first cache miss.
    for (Bank bank : banks) {
        const auto i = unsigned(bank);
        const Table table{m,metadata+Table::stride*i};
        uint32_t n = 0;
        for (; n<table.count(); ++n) {
            m.put32(records[i],metadata + (m.u32(records[i])-offset));
            records[i] += Record::stride;
        }
        ctx->r3 = extend(n);
    }
    ctx->r4 = extend(records[0]);
    ctx->r5 = extend(records[1]);
    ctx->r6 = extend(records[2]);
    ctx->r7 = extend(metadata+Table::stride);
    ctx->r8 = extend(metadata+2*Table::stride);
    ctx->r2 = 1;
}

namespace {
Address fetch_record(Frame& f, Catalog catalog, Bank bank, Record record) {
    if (const Address hit = record.cached()) return hit;
    Address data;
    const auto payload = record.payload();
    if (payload.compressed()) {
        const Address packed = f.call(entry::allocate,payload.size());
        if (bank==Bank::secondary) f.cpu.r5 = extend(packed);
        if (!packed) return 0;
        f.call(entry::rom_copy,catalog.rom(bank)+record.offset(),packed,record.payload().size());
        // The size prefix precedes the Yay0 header. Publish the buffer
        // before resolving nested dependencies, just like the raw path.
        data = f.call(entry::allocate,f.mem.u32(packed));
        record.cache(data);
        if (data) f.call(entry::decompress,packed+4,data);
        f.call(entry::release,packed);
    } else {
        data = f.call(entry::allocate,payload.size());
        record.cache(data);
        if (!data) return 0;
        f.call(entry::rom_copy,catalog.rom(bank)+record.offset(),data,record.payload().size());
    }
    if (bank==Bank::secondary) return data;
    // The original compressed primary path still calls the fixup after
    // freeing its temporary even if the output allocation returned null.
    const Address fixup = bank==Bank::models ? entry::relocate_models : entry::relocate_commands;
    if (f.call(fixup,catalog.at,data)) return data;
    f.call(entry::release,data);
    record.cache(0);
    return 0;
}

void fetch_named(Frame& f, Bank bank) {
    const Catalog catalog{f.mem,uint32_t(f.cpu.r4)};
    const Address name = uint32_t(f.cpu.r5);
    const auto hash = uint8_t(f.call(entry::name_hash,name));
    const Table table = catalog.table(bank);
    const Address range = table.bucket(hash);
    const uint32_t first = f.mem.u16(range), count = f.mem.u16(range+2);
    const Address records = table.records();
    // Empty buckets leave v1 holding the record array. Otherwise it reports
    // whether a name matched, independent of whether loading succeeded.
    f.cpu.r3 = extend(records);
    for (uint32_t i=0; i<count; ++i) {
        const Record record{f.mem,records + Record::stride*(first+i)};
        if (f.call(entry::compare,record.name(),name)==0) {
            const Address data = bank==Bank::secondary
                ? f.call(entry::load_record,catalog.at,record.at)
                : fetch_record(f,catalog,bank,record);
            f.cpu.r2 = extend(data);
            f.cpu.r3 = 1;
            return;
        }
        f.cpu.r3 = (i+1<count);
    }
    f.cpu.r2 = 0;
}
} // namespace

void resource_load_secondary_record(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,40,16,5};
    const Catalog catalog{f.mem,uint32_t(ctx->r4)};
    const Record record{f.mem,uint32_t(ctx->r5)};
    ctx->r2 = extend(fetch_record(f,catalog,Bank::secondary,record));
}

void resource_load_secondary(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,48,16,6};
    fetch_named(f,Bank::secondary);
}

void resource_load_models(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,16,8};
    fetch_named(f,Bank::models);
}

void resource_load_commands(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,16,8};
    fetch_named(f,Bank::commands);
}

void resource_evict_secondary(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,40,16,4};
    const Catalog catalog{f.mem,uint32_t(ctx->r4)};
    const Address data = uint32_t(ctx->r5);
    const Address records = catalog.table(Bank::secondary).records();
    ctx->r3 = 0;
    for (uint32_t i=0; i<catalog.table(Bank::secondary).count(); ++i) {
        const Record record{f.mem,records+Record::stride*i};
        if (record.cached()!=data) continue;
        f.call(entry::release,data);
        record.cache(0);
        ctx->r3 = 1;
        return;
    }
    ctx->r2 = 0;
}

void resource_flush_catalog(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,64,40,5};
    const Catalog catalog{f.mem,uint32_t(ctx->r4)};
    const std::array tables{catalog.table(Bank::models),catalog.table(Bank::commands),
                            catalog.table(Bank::secondary)};
    const std::array records{tables[0].records(),tables[1].records(),tables[2].records()};
    ctx->r3 = extend(tables[2].at);
    ctx->r5 = extend(records[0]);
    bool visited = false;
    for (Bank bank : banks) {
        // A nonempty model pass reloads the command header. The secondary
        // header is always reloaded, including after an empty command pass.
        Table table = (bank==Bank::secondary || visited) ? catalog.table(bank)
                                                        : tables[unsigned(bank)];
        for (uint32_t i=0; i<table.count(); ++i) {
            const Record record{f.mem,records[unsigned(bank)] + Record::stride*i};
            if (const Address data = record.cached()) {
                f.call(entry::release,data);
                record.cache(0);
            }
            table = catalog.table(bank);
            visited = true;
        }
    }
    ctx->r2 = 0;
}

void resource_close_catalog(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const Catalog catalog{f.mem,uint32_t(ctx->r4)};
    f.call(entry::flush);
    f.call(entry::release,catalog.table(Bank::models).at);
}
} // namespace recovered
