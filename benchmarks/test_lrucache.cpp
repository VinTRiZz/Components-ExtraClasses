#include "cache/lrucache.hpp"
#include <benchmark/benchmark.h>

#include <Components/ExtraClasses/Cache/LRU.h>

// Implementation in commit cdd8c9f45b33700575d3e23e6800acde479ec0b9
/*
Run on (32 X 5752 MHz CPU s)
CPU Caches:
  L1 Data 48 KiB (x16)
  L1 Instruction 32 KiB (x16)
  L2 Unified 1024 KiB (x16)
  L3 Unified 98304 KiB (x2)
Load Average: 1.53, 0.79, 0.56

BM_CacheHitrate<64>               2.20 ns         2.20 ns    318458905 items_per_second=453.624M/s
BM_CacheHitrate<512>              2.20 ns         2.20 ns    317257496 items_per_second=454.275M/s
BM_CacheHitrate<4096>             2.18 ns         2.18 ns    323643477 items_per_second=459.245M/s
BM_CacheHitrate<32768>            2.29 ns         2.29 ns    306428439 items_per_second=436.899M/s
BM_CacheHitrate<100'000>          2.70 ns         2.70 ns    262893900 items_per_second=370.366M/s
BM_CacheHitrate<5'000'000>        4.53 ns         4.53 ns    116962193 items_per_second=220.931M/s
BM_CachePutEvict<64>              14.6 ns         14.6 ns     48180121 items_per_second=68.6096M/s
BM_CachePutEvict<512>             14.5 ns         14.5 ns     48324400 items_per_second=68.9877M/s
BM_CachePutEvict<4096>            14.5 ns         14.5 ns     48323608 items_per_second=69.0062M/s
BM_CachePutEvict<32768>           14.6 ns         14.6 ns     47791949 items_per_second=68.4152M/s
BM_CachePutEvict<100'000>         15.7 ns         15.7 ns     47494399 items_per_second=63.6611M/s
BM_CachePutEvict<5'000'000>       20.2 ns         20.2 ns     36529419 items_per_second=49.5993M/s
 */

template <size_t CacheSize>
static void BM_CacheHitrate(benchmark::State& state) {
    ExtraClasses::LRUCache<uint64_t, uint64_t, CacheSize> cache;

    // Fill cache
    std::vector<uint64_t> keys(CacheSize);
    for (size_t i = 0; i < CacheSize; ++i) {
        keys[i] = static_cast<uint64_t>(i);
        cache.put(keys[i], static_cast<uint64_t>(i * 10));
    }

    // Access cache
    size_t idx = 0;
    for (auto _ : state) {
        auto key = keys[idx++ % CacheSize];
        auto val = cache.get(key);
        benchmark::DoNotOptimize(val);
    }

    state.SetItemsProcessed(state.iterations());
}
// Check linearity
BENCHMARK_TEMPLATE(BM_CacheHitrate, 64);
BENCHMARK_TEMPLATE(BM_CacheHitrate, 512);
BENCHMARK_TEMPLATE(BM_CacheHitrate, 4096);
BENCHMARK_TEMPLATE(BM_CacheHitrate, 32768);
BENCHMARK_TEMPLATE(BM_CacheHitrate, 100'000);   // 800k ~ 7 Kb
BENCHMARK_TEMPLATE(BM_CacheHitrate, 5'000'000); // To expect for RAM to be used


template <size_t CacheSize>
static void BM_CachePutEvict(benchmark::State& state) {
    ExtraClasses::LRUCache<uint64_t, uint64_t, CacheSize> cache;

    uint64_t key = 0;
    for (auto _ : state) {
        cache.put(key, key);
        benchmark::ClobberMemory();
        ++key;
    }

    state.SetItemsProcessed(state.iterations());
}
// Check linearity
BENCHMARK_TEMPLATE(BM_CachePutEvict, 64);
BENCHMARK_TEMPLATE(BM_CachePutEvict, 512);
BENCHMARK_TEMPLATE(BM_CachePutEvict, 4096);
BENCHMARK_TEMPLATE(BM_CachePutEvict, 32768);
BENCHMARK_TEMPLATE(BM_CachePutEvict, 100'000);  // 800k ~ 7 Kb
BENCHMARK_TEMPLATE(BM_CachePutEvict, 5'000'000); // To expect for RAM to be used


// ============================= //
BENCHMARK_MAIN();