# nasdaq-itch-cpp

A NASDAQ TotalView-ITCH 5.0 feed handler written in modern C++. Parses the
full 24-message protocol from raw binary, reconstructs live order state, and
maintains a per-symbol price-level order book.

Validated against real exchange data: Aug 30, 2019, **310,317,357 messages**,
top-of-book reconstructions for AAPL match published prices.

## Status

Single-threaded

| Metric      | Value                                                  |
| ----------- | ------------------------------------------------------ |
| Throughput  | **4.15 M messages/sec**                                |
| Wall time   | **74.8 s** for 310M msgs                               |
| Improvement | **+65%** vs baseline                                   |
| Validation  | byte for byte against snapshots at 10:00, 12:00, 15:30 |

## Build

Requires CMake 3.20+ and a C++20 compiler. Tested on GCC 13, Linux/WSL2

```bash
cmake -S . -B build
cmake --build build -j
```

## Run

The binary expects `data.itch` in the current working directory:

```bash
cd /path/to/data
ln -s /path/to/your.NASDAQ_ITCH50 data.itch
/path/to/build/itch
```

The `.itch` data file (13 GB) is gitignored

For benchmark-quality measurements:

```bash
./bench.sh 3   # runs 3 times, prints all wall times for median selection
```

## Architecture

```
    data.itch   ───▶   read    ───▶   parse   ───▶   apply_event
    (~13 GB)           (4 MB           Event          (book + map)
                       buffer)         variant
```

Single-threaded loop. Parser produces an `Event` tagged-union per message.
`apply_event` updates the order map and the price-level book

## Project layout

```
nasdaq-itch-cpp/
├── CMakeLists.txt
├── bench.sh                       # benchmark runner
├── include/itch/
│   ├── reader.h                   # big-endian readers
│   ├── messages.h                 # 24 ITCH message structs (spec sections 1.1–1.8)
│   ├── parser.h                   # parse_* function declarations
│   ├── event.h                    # parsed message struct
│   ├── book.h                     # Order, PriceLevels
│   ├── book_state.h               # BookState, apply_event declaration
│   └── histogram.h                # exponential-bucket latency histogram
├── src/
│   ├── main.cpp                   # read loop, snapshot triggers, summary
│   ├── parser.cpp                 # parse_* implementations
│   ├── event.cpp                  # typed Event conversion
│   └── book_state.cpp             # apply_event: order map + price level updates
├── docs/
│   ├── main_single_threaded.cpp   # for reference
│   └── main_threaded.cpp          # SPSC threaded version (negative result)
├── experiments/spsc/
│   ├── spsc_queue.h               # lock-free SPSC ring buffer
│   └── spsc_test.cpp              # validation: 250 M items/sec, ordering correct
├── flamegraphs/
│   └── flamegraph_baseline.svg    # before optimisation
│   └── flamegraph_optimised.svg   # after optimisation
└── third_party/robin_hood/
    └── robin_hood.h               # open-addressed hash map
```

## Benchmarks

Hardware: AMD Ryzen 5 7600 (6c/12t, Zen 4), 16 GB DDR5, NVMe SSD, WSL2 Ubuntu 24.04, GCC 13.
Workload: 310,317,357 messages from NASDAQ ITCH 5.0, Aug 30, 2019, ~13 GB uncompressed.
All measurements are median of 3 runs.

### Optimisation journey

| Version | Change                                                       | M msg/s  | Wall time | vs Baseline | Notes                                                                                                                                                                                                                                    |
| ------- | ------------------------------------------------------------ | -------- | --------- | ----------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1       | Baseline: `std::map` price levels, `std::string` keys, `-O2` | 2.52     | 123 s     | —           | Initial measurement infrastructure                                                                                                                                                                                                       |
| 2       | `uint64_t` symbol keys (replaces `std::string`)              | 2.10\*   | 148 s\*   | neutral     | Expected a win, but got nothing. Reason: short symbols already fit in std::string (SSO), so there was no heap allocation to remove                                                                                                       |
| 3       | `std::unordered_map` for price levels                        | 2.82     | 110 s     | +12%        | First measurement-clearing optimisation. Swapping std::map (tree) for a hash map removes pointer chasing and node allocations                                                                                                            |
| 4       | 4 MB user-buffered I/O                                       | 2.86     | 108 s     | +13%        | Almost no impact. Confirms the workload is CPU-bound, not I/O-bound (disk was never the bottleneck)                                                                                                                                      |
| 5       | Memory diagnostics, no code change                           | 3.07     | 101 s     | +22%        | Re-baselined performance. Found working set ~37 MB which is much larger than cache so cache misses are a key cost                                                                                                                        |
| **6**   | **`robin_hood::unordered_map` for orders + price levels**    | **4.25** | **73 s**  | **+69%**    | **Largest single implementation win.** Diagnostic-led: case-D sub-timer showed `orders.find` (134 ns) and inner `levels op` (118 ns) dominated. Open addressing eliminated per-entry heap allocations and cache pointer-chasing          |
| 7       | Refactor: switch consumes `Event` variant                    | 4.12     | 75 s      | +63%        | Slight slowdown, but cleaner design. Separates parsing from processing and prepares for threading                                                                                                                                        |
| 8.1     | Bundle state into `BookState` struct, extract `apply_event`  | 4.22     | 73 s      | +67%        | Neutral refactor for threading prep                                                                                                                                                                                                      |
| **8.2** | **SPSC ring buffer threading**                               | **3.42** | **91 s**  | **+36%**    | **−19% from Phase 1.** Reverted; preserved in `docs/main_threaded.cpp`.Slower. Producer (~20 ns) is much cheaper than consumer (~220 ns), so the queue fills and adds overhead (copies, atomics, cache bouncing). No real parallel gain. |
| 9 final | Single-threaded restored, comments tidied                    | 4.15     | 75 s      | +65%        | Current state                                                                                                                                                                                                                            |

(\*) Version 2 numbers reflect machine noise during measurement; the change itself was neutral.

### Case 'D' (Order Delete) breakdown - before vs after optimisation

Case D was 41% of total time at baseline. Sub-timing within the case body identified the actual cost areas:

| Component      | (std::map) | (robin_hood) | Δ        |
| -------------- | ---------- | ------------ | -------- |
| parse          | 20 ns      | 19 ns        | —        |
| `orders.find`  | 134 ns     | 78 ns        | −42%     |
| `book.find`    | 41 ns      | 39 ns        | —        |
| levels op      | 118 ns     | 64 ns        | −46%     |
| `orders.erase` | 66 ns      | 21 ns        | −68%     |
| **total**      | **382 ns** | **222 ns**   | **−42%** |

### Latency distribution (Add Order, baseline)

Exponential-bucket histogram, all 136 M Add Orders measured:

```
P50:     256 ns
P90:    1024 ns
P99:    1024 ns
P99.9:  2048 ns
Max:    8.6 ms       *outlier driven by std::unordered_map rehash
Avg:     263 ns
```

The 33,000 ratio between max and median is the signature of a workload with
cache-miss tails and rare allocator events. Tail behavior is workload-realistic,
trading risk systems care about P99.9 more than averages.

### Flamegraph: before vs after

`flamegraphs/flamegraph_baseline.svg`: the std::map operations on
price levels are visible as a wide horizontal block, alongside std::string
hash and compare operations from the symbol keys. Together they account for
roughly 40% of CPU time.

`flamegraphs/flamegraph_optimised.svg`: both blocks are gone.
The std::map block was eliminated by switching to unordered_map and
later robin_hood. The std::string block was eliminated by switching
to uint64 symbol keys. Remaining visible CPU time is dominated by
clock_gettime calls from per-case diagnostic instrumentation, plus
hash table work in robin_hood::detail::Table.

## Threading experiment (negative result)

Versions 8.1 to 8.2 attempted to split the pipeline across two threads connected by a
lock-free SPSC ring buffer:

```
Producer thread                       Consumer thread
──────────────                        ──────────────
read 2 bytes -> length                 try_pop() -> Event
read length bytes -> msg               apply_event(ev, state)
parse_event(msg) -> Event              loop
push to SPSC queue (4 MB, 64K slots)
loop
```

The SPSC queue itself was correct: 250 M items/sec in isolation, ordering
verified across 10 runs, validated with a 64-slot
buffer.

End to end on the real workload, throughput dropped from 4.22 M msg/s to
**3.42 M msg/s, a 19% regression**.

### Why it didn't help

Per-case sub-timing showed:

- Producer-side work (`parse_event`): ~20 ns per message
- Consumer-side work (`apply_event`, dominated by case D): ~220 ns per message

The pipeline is **consumer-bound by an order of magnitude**. With work this
imbalanced, the producer cannot pipeline through the consumer's stalls so it
fills the queue and spins on `try_push`. The added cost of:

- Memcpying a 64 byte `Event` per push and per pop (40 GB total memory traffic)
- Cache line bouncing on `head`/`tail` atomics across cores
- Thread scheduling overhead

which is not offset by any meaningful overlap of useful work.

### Conclusion

SPSC queues help when:

- Producer and consumer have comparable per-message cost
- Consumer's stalls are predictable (deterministic CPU work, not cache misses)
- The pipeline depth allows real overlap

This workload satisfies none of those. The right tool here is single-threaded
with cache-friendly data structures, which is what the final state uses.

The threaded code is preserved in `docs/main_threaded.cpp` and the SPSC ring
buffer remains in `experiments/spsc/`.

## Methodology notes

- Optimisation decisions were data driven. Each change was
  benchmarked (median of 3 runs) and rolled back if no measurable improvement
  cleared the 7% machine noise floor.
- Validation criterion: byte for byte equivalence in the summary output before
  and after each change. Any divergence in counts or in AAPL snapshot prices
  was treated as a bug.
- Hardware noise floor was characterised: 3 sequential runs of an
  unchanged binary spread by 5-10% wall time on this machine (WSL2,
  background Windows processes). All optimisation claims are sized against
  this floor.

## What this taught me

1. **String allocation wasn't the bottleneck I thought it was**.
   `std::string` with 8-character symbols hits Small String Optimisation on
   modern libstdc++ and never touches the heap. This optimisation
   was neutral.

2. **`std::map` is much slower than `std::unordered_map` which is much slower than
   open-addressed hash tables**.
   The robin_hood swap was a +38% throughput change from one drop-in library.

3. **Threading isn't always beneficial, and parallelism isn't always worth pursuing**
   On a workload where the consumer is 10x slower than the
   producer, a queue between them just adds overhead.

## License

MIT.
