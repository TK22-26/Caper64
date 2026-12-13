#include "audio_filter.h"

namespace recovered {
using namespace audio;
namespace {

constexpr uint32_t rate_data = revision(0x80094268,0x800942C8);
constexpr uint32_t log_table = rate_data + 24;
constexpr uint32_t constants = log_table + 64;

int32_t truncate_double(double value) {
    return value >= -2147483648.0 && value < 2147483648.0 ? int32_t(value) : INT32_MIN;
}

// Split a ratio into a signed fraction and a power of two. The exponent is
// also the original routine's working storage, so each update is observable.
double normalize(Memory mem,double ratio,uint32_t power,uint32_t bounds,gpr* last = nullptr) {
    mem.put32(power,0);
    if (ratio == 0) return ratio;
    const bool positive = ratio > 0;
    double fraction = positive ? ratio : -ratio;
    const auto high = read_double(mem,bounds);
    if (fraction >= high) {
        const auto half = read_double(mem,bounds+8);
        do {
            fraction *= half;
            const auto exponent = mem.u32(power)+1;
            mem.put32(power,exponent);
            if (last) *last = extend(exponent);
        } while (fraction >= high);
    }
    const auto low = read_double(mem,bounds+16);
    while (fraction < low) {
        fraction += fraction;
        const auto exponent = mem.u32(power)-1;
        mem.put32(power,exponent);
        if (last) *last = extend(exponent);
    }
    return positive ? fraction : -fraction;
}

double approximate_root(Memory mem,uint32_t work,double ratio,double reciprocal) {
    // Approximate log2 using the eight mantissa bins copied into the frame.
    for (unsigned row=0; row<64; row+=16) {
        uint32_t words[4];
        for (unsigned i=0;i<4;++i) words[i] = mem.u32(log_table+row+4*i);
        for (unsigned i=0;i<4;++i) mem.put32(work+row+4*i,words[i]);
    }
    const auto steps = uint32_t(truncate_double(reciprocal * read_double(mem,constants+8)));
    const auto mantissa = normalize(mem,ratio,work+64,constants+16);
    const auto bucket = truncate_double(mantissa * read_double(mem,constants+40));
    auto logarithm = read_double(mem,work+uint32_t(bucket)*8-64);
    logarithm += mem.s32(work+64);
    logarithm *= read_double(mem,constants+48);
    const auto scale = read_double(mem,constants+56);
    auto rate = read_double(mem,constants+64);
    auto factor = logarithm / scale + rate;
    // Binary exponentiation, then convert to the eight-sample RSP interval.
    for (auto n=steps; n; n>>=1) {
        if (n & 1) rate *= factor;
        factor *= factor;
    }
    for (int i=0;i<3;++i) rate *= rate;
    return rate;
}
} // namespace

void split_envelope_ratio(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    ctx->f0.d = normalize(mem,ctx->f12.d,ctx->r6,rate_data,&ctx->r2);
}

void compute_envelope_rate(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const uint32_t work = uint32_t(ctx->r29)-72;
    ctx->r29 = extend(work);
    const auto duration = mem.s32(work+88);
    const auto one = read_double(mem,constants);
    const auto fraction = mem.u32(work+92);
    const auto start = ctx->f12.d, target = ctx->f14.d;
    if (!duration) {
        const bool rising = start <= target;
        ctx->f0.d = 0;
        mem.put16(fraction,rising ? 65535 : 0);
        ctx->r2 = rising ? 32767 : 0;
    } else {
        const double ratio = (target < one ? one : target) / (start <= 0 ? one : start);
        const auto rate = approximate_root(mem,work,ratio,one/duration);
        const auto whole = int16_t(truncate_double(rate));
        ctx->r2 = extend(whole);
        ctx->f0.d = (rate - whole) * read_double(mem,constants+72);
        ctx->r3 = extend(truncate_double(ctx->f0.d));
        mem.put16(fraction,ctx->r3);
    }
    ctx->r29 = extend(work+72);
}

} // namespace recovered
