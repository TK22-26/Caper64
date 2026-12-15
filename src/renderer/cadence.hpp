#pragma once
#include <chrono>
#include <cstdint>
#include <cstdio>

namespace caper::motion {
// A slow device can miss every other pose if it keeps trying to render
// eight images per update. In that case space fewer poses evenly across
// the same interval. The saved preference and game clock never change.
class Budget {
    uint32_t source=0, requested=0, rate=0;
    unsigned busy=0, spare=0;
    uint64_t peak=0;
public:
    uint32_t begin(uint32_t original,uint32_t target) {
        if(!original || original>=target || source!=original || requested!=target) {
            *this={};
            source=original<target?original:0;
            requested=rate=target;
        }
        return rate;
    }

    void record(int64_t elapsedUs,uint32_t images) {
        if(!source || !images || elapsedUs<=0) return;
        const uint64_t cost=uint64_t(elapsedUs)/images;
        const auto next=rate+source<requested?rate+source:requested;
        // Reduce only after three consecutive expensive updates. Allow
        // one image's worth of headroom on batches larger than two.
        // The gap between the drop and recovery thresholds avoids
        // toggling the pace on every small change in rendering time.
        if(rate>source && cost>970000/rate) {
            spare=0;
            peak=0;
            if(++busy<3) return;
            uint32_t slots=uint32_t(960000/cost/source);
            if(slots>2) --slots;
            rate=(slots?slots:1)*source;
        } else if(rate<requested && cost<820000/next) {
            busy=0;
            if(cost>peak) peak=cost;
            if(++spare<12) return;
            // Return immediately to full speed after sustained recovery.
            rate=peak<820000/requested ? requested : next;
        }
        busy=spare=0;
        peak=0;
    }
};

// Scooby renders scenes every second NTSC field. Keep the fractional
// remainder across scenes, including rates like 144 and 165. A cut, menu
// or target change starts a new timeline. One sample consumes one slot,
// even if it is too late to display that sample.
class Cadence {
    uint32_t source=0, target=0, remainder=0, phase=0;
public:
    void reset() { *this={}; }

    uint32_t begin(uint32_t original,uint32_t rate,int64_t waitUs=0) {
        if(!original || rate<=original) { reset(); return 1; }
        if(original!=source || rate!=target) remainder=0;
        source=original;
        target=rate;
        phase=source-remainder;
        const auto slots=(target+remainder)/source;
        remainder=(target+remainder)%source;
        // The previous present can block this workload at startup or
        // after a stall. Consume overdue slots here, including the sole
        // midpoint at 60 Hz. Always keep the last pose in the interval.
        const auto missed=waitUs<=0?0u:waitUs>=1000000?slots:
            uint32_t((uint64_t(waitUs)*rate)/1000000);
        const auto skip=missed<slots?missed:slots-1;
        phase+=skip*source;
        return slots-skip;
    }

    float sample() {
        const auto tick=phase;
        phase+=source;
        return float(tick)/float(target);
    }
};

// Count successful swap-chain calls over a continuous stretch of play.
// This is independent of selected target, simulation speed and scanout.
class PresentSample {
    using Clock=std::chrono::steady_clock;
    Clock::time_point start{},last{};
    uint32_t rate=0,count=0;
    bool reported=false;
public:
    void record(uint32_t target) {
        if(rate!=target) { rate=target; count=0; reported=false; }
        if(!target || reported) return;
        const auto now=Clock::now();
        if(!count || now-last>std::chrono::milliseconds(200)) {
            count=0;
            start=now;
        }
        last=now;
        const double seconds=std::chrono::duration<double>(now-start).count();
        if(seconds>=4.0) {
            std::fprintf(stderr,"Native high refresh: %u Hz target, %.2f presentations/s over %.2f seconds.\n",
                         target,count/seconds,seconds);
            reported=true;
        }
        ++count;
    }
};

// Preserve the original deadline after a slightly late wakeup. Restart the
// schedule after a missed slot instead of rushing two images to the display.
// Adapted from JFG v1.5.2 presentation_cadence.hpp.
template<class Clock,class Duration>
inline std::chrono::time_point<Clock,Duration> anchor(
    std::chrono::time_point<Clock,Duration> previous,
    std::chrono::time_point<Clock,Duration> actual,Duration period) {
    using Time=std::chrono::time_point<Clock,Duration>;
    if(previous==Time{} || period<=Duration::zero()) return actual;
    const auto due=previous+period;
    if(actual<due || actual-due>=period/2) return actual;
    return due;
}
} // namespace caper::motion
