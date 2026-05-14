#pragma once

#include <cstdint>

// Exponential-bucket histogram for nanosecond latency
//   bucket[0]:  0-1 ns
//   bucket[1]:  1-2 ns
//   bucket[2]:  2-4 ns
//   bucket[i]:  [2^(i-1), 2^i)
//   bucket[63]: 2^62 to 2^63 ns (covers everything)
struct Histogram {
    uint64_t buckets[64] = {0};
    uint64_t count = 0;
    uint64_t sum   = 0;
    uint64_t max   = 0;

    void record(uint64_t ns) {
        ++count;
        sum += ns;
        if (ns > max) max = ns;

        int idx = (ns == 0) ? 0 : (64 - __builtin_clzll(ns));
        if (idx > 63) idx = 63;
        ++buckets[idx];
    }

    uint64_t percentile(double p) const {
        uint64_t target = static_cast<uint64_t>(count * p);
        uint64_t running = 0;
        for (int i = 0; i < 64; ++i) {
            running += buckets[i];
            if (running >= target) {
                return (i == 0) ? 1 : (1ULL << i);
            }
        }
        return max;
    }
};
