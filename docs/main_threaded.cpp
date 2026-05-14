#include "itch/book.h"
#include "itch/book_state.h"
#include "itch/event.h"
#include "itch/histogram.h"
#include "itch/messages.h"
#include "itch/parser.h"
#include "itch/reader.h"
#include "itch/spsc_queue.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <thread>
#include <unordered_map>
#include <vector>


#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
    #include <immintrin.h>
    #define ITCH_PAUSE() _mm_pause()
#else
    #define ITCH_PAUSE() std::this_thread::yield()
#endif


constexpr size_t QUEUE_SIZE = 65536;

using Queue = SPSCQueue<Event, QUEUE_SIZE>;


void print_top_of_book(const char* symbol_chars,
                       const std::unordered_map<uint64_t, PriceLevels>& book,
                       int depth = 5) {
    uint64_t sym;
    std::memcpy(&sym, symbol_chars, 8);

    auto it = book.find(sym);
    if (it == book.end()) {
        std::cout << "Symbol not found in book.\n";
        return;
    }
    const PriceLevels& levels = it->second;

    // Build sorted vectors
    // Bids: highest price first (sort descending)
    // Asks: lowest price first (sort ascending)
    std::vector<std::pair<uint32_t, uint64_t>> bid_levels;
    bid_levels.reserve(levels.bids.size());
    for (const auto& kv : levels.bids) {
        bid_levels.emplace_back(kv.first, kv.second);
    }
    std::vector<std::pair<uint32_t, uint64_t>> ask_levels;
    ask_levels.reserve(levels.asks.size());
    for (const auto& kv : levels.asks) {
        ask_levels.emplace_back(kv.first, kv.second);
    }
    std::sort(bid_levels.begin(), bid_levels.end(), std::greater<>{});
    std::sort(ask_levels.begin(), ask_levels.end());

    std::cout << "\n=== ";
    std::cout.write(symbol_chars, 8);
    std::cout << " ===\n";
    std::cout << "       BIDS                  ASKS\n";
    std::cout << "  Price       Shares     Price       Shares\n";

    for (int i = 0; i < depth; ++i) {
        if (i < (int)bid_levels.size()) {
            std::printf("  %-10.4f  %-8lu", bid_levels[i].first / 10000.0, bid_levels[i].second);
        } else {
            std::printf("  %-10s  %-8s", "-", "-");
        }
        if (i < (int)ask_levels.size()) {
            std::printf("   %-10.4f  %-8lu", ask_levels[i].first / 10000.0, ask_levels[i].second);
        } else {
            std::printf("   %-10s  %-8s", "-", "-");
        }
        std::printf("\n");
    }

    if (!bid_levels.empty() && !ask_levels.empty()) {
        std::printf("\nBest bid: %.4f   Best ask: %.4f   Spread: %.4f\n",
                    bid_levels[0].first / 10000.0,
                    ask_levels[0].first / 10000.0,
                    (ask_levels[0].first - bid_levels[0].first) / 10000.0);
    }
    std::cout << "\n";
}

uint64_t avg_ns(uint64_t ns, uint64_t count) {
    return count == 0 ? 0 : ns / count;
}

static void producer_thread(std::ifstream& in,
                            Queue& queue,
                            std::atomic<bool>& done,
                            std::atomic<uint64_t>& produced_count) {
    constexpr size_t BUF_SIZE = 4 * 1024 * 1024;
    std::vector<uint8_t> read_buf(BUF_SIZE);
    size_t buf_pos = 0;
    size_t buf_end = 0;

    // Refill the buffer until at least 'needed' unread bytes are available
    // Moves leftover unread bytes to the front before reading more
    // Returns false if the file ends before enough bytes are available
    auto ensure_bytes = [&](size_t needed) -> bool {
        if (buf_end - buf_pos >= needed) return true;
        size_t leftover = buf_end - buf_pos;
        if (leftover > 0) {
            std::memmove(read_buf.data(), read_buf.data() + buf_pos, leftover);
        }
        buf_pos = 0;
        buf_end = leftover;
        in.read(reinterpret_cast<char*>(read_buf.data() + buf_end),
                BUF_SIZE - buf_end);
        buf_end += in.gcount();
        return buf_end - buf_pos >= needed;
    };

    uint64_t local_count = 0;
    Event ev;

    while (true) {
        if (!ensure_bytes(2)) break;
        uint16_t length = read_be16(read_buf.data() + buf_pos);
        buf_pos += 2;

        if (!ensure_bytes(length)) break;
        const uint8_t* msg = read_buf.data() + buf_pos;
        buf_pos += length;

        ++local_count;

        ev = parse_event(msg, length);

        // Push parsed event to the consumer thread
        while (!queue.try_push(ev)) {
            ITCH_PAUSE();
        }

        if (local_count % 10'000'000 == 0) {
            std::cerr << "produced " << local_count / 1'000'000 << "M messages\n";
        }
    }

    produced_count.store(local_count, std::memory_order_relaxed);
    // Signal to the consumer that no more items will be pushed
    done.store(true, std::memory_order_release);
}

static void consumer_thread(Queue& queue,
                            std::atomic<bool>& done,
                            BookState& state,
                            std::atomic<uint64_t>& consumed_count) {
    Event ev;
    uint64_t local_count = 0;

    while (true) {
        // Try to pop one parsed event from the producer consumer queue
        if (queue.try_pop(ev)) {
            apply_event(ev, state);
            ++local_count;

            if (local_count % 1'000'000 == 0 && state.orders.size() > state.peak_orders) {
                state.peak_orders = state.orders.size();
            }
        // If the queue is currently empty, check whether the producer is finished
        } else if (done.load(std::memory_order_acquire)) {
            while (queue.try_pop(ev)) {
                apply_event(ev, state);
                ++local_count;
            }
            break;
        } else {
            // Queue is empty but producer is not done yet
            ITCH_PAUSE();
        }
    }

    consumed_count.store(local_count, std::memory_order_relaxed);
}

int main() {
    std::ifstream in("data.itch", std::ios::binary);
    if (!in) {
        std::cerr << "could not open data.itch\n";
        return 1;
    }

    // All consumer side states
    BookState state;
    state.orders.reserve(5'000'000);
    state.book.reserve(20'000);

    Queue queue;
    std::atomic<bool> producer_done{false};
    std::atomic<uint64_t> produced_count{0};
    std::atomic<uint64_t> consumed_count{0};

    auto t_start = std::chrono::steady_clock::now();

        std::thread cons(consumer_thread,
                     std::ref(queue),
                     std::ref(producer_done),
                     std::ref(state),
                     std::ref(consumed_count));

    std::thread prod(producer_thread,
                     std::ref(in),
                     std::ref(queue),
                     std::ref(producer_done),
                     std::ref(produced_count));

    prod.join();
    cons.join();

    auto t_end = std::chrono::steady_clock::now();
    double elapsed_sec = std::chrono::duration<double>(t_end - t_start).count();

    uint64_t tm_count = consumed_count.load();

    
    std::cout << "\n----------------------------------------          \n";
    std::cout << "Total messages:              " << tm_count             << "\n\n";
    std::cout << "Total messages produced:     " << produced_count.load()<< "\n";
    std::cout << "Total messages consumed:     " << consumed_count.load()<< "\n\n";    
    std::cout << "1.1 System Event (S):        " << state.se_count       << "\n";
    std::cout << "1.2.1 Stock Directory (R):   " << state.sd_count       << "\n";
    std::cout << "1.2.2 Stock Trading (H):     " << state.sta_count      << "\n";
    std::cout << "1.2.3 Reg SHO (Y):           " << state.rs_count       << "\n";
    std::cout << "1.2.4 Market Participant(L): " << state.mpp_count      << "\n";
    std::cout << "1.2.5.1 MWCB Decline (V):    " << state.md_count       << "\n";
    std::cout << "1.2.5.2 MWCB Status (W):     " << state.ms_count       << "\n";
    std::cout << "1.2.6 IPO Quoting (K):       " << state.ipo_count      << "\n";
    std::cout << "1.2.7 LULD Collar (J):       " << state.lac_count      << "\n";
    std::cout << "1.2.8 Operational Halt (h):  " << state.oh_count       << "\n";
    std::cout << "1.3.1 Add Order (A):         " << state.ao_count       << "\n";
    std::cout << "1.3.2 Add Order MPID (F):    " << state.aom_count      << "\n";
    std::cout << "1.4.1 Order Executed (E):    " << state.oe_count       << "\n";
    std::cout << "1.4.2 Order Exec/Price (C):  " << state.oep_count      << "\n";
    std::cout << "1.4.3 Order Cancel (X):      " << state.oc_count       << "\n";
    std::cout << "1.4.4 Order Delete (D):      " << state.od_count       << "\n";
    std::cout << "1.4.5 Order Replace (U):     " << state.orp_count      << "\n";
    std::cout << "1.5.1 Trade (P):             " << state.t_count        << "\n";
    std::cout << "1.5.2 Cross Trade (Q):       " << state.ct_count       << "\n";
    std::cout << "1.5.3 Broken Trade (B):      " << state.bt_count       << "\n";
    std::cout << "1.6 NOII (I):                " << state.noii_count     << "\n";
    std::cout << "1.7 RPII (N):                " << state.rpii_count     << "\n";
    std::cout << "1.8 DLCR (O):                " << state.dlcr_count     << "\n\n";
    std::cout << "Unknown:                     " << state.unk_count      << "\n\n";
    std::cout << "Peak orders in book:         " << state.peak_orders    << "\n";
    std::cout << "Peak Order memory:           "
              << (state.peak_orders * sizeof(Order)) / (1024 * 1024)     << " MB\n";
    std::cout << "sizeof(Order):               " << sizeof(Order)        << " bytes\n";
    std::cout << "Final orders in book:        " << state.orders.size()  << "\n";
    std::cout << "Symbols seen:                " << state.book.size()    << "\n";

    // Count total price levels across all symbols
    uint64_t total_levels = 0;
    for (const auto& [symbol, levels] : state.book) {
        total_levels += levels.bids.size() + levels.asks.size();
    }
    std::cout << "Total price levels (final):  " << total_levels << "\n";
    std::cout << "\n----------------------------------------        \n";
    std::cout << "Per-case time (total seconds)" << "\n\n";
    std::cout << "  Add Order (A):              " << state.ns_A / 1e9
              << " s  (" << avg_ns(state.ns_A, state.ao_count)  << " ns avg)\n";
    std::cout << "  Add Order MPID (F):         " << state.ns_F / 1e9
              << " s  (" << avg_ns(state.ns_F, state.aom_count) << " ns avg)\n";
    std::cout << "  Order Executed (E):         " << state.ns_E / 1e9
              << " s  (" << avg_ns(state.ns_E, state.oe_count)  << " ns avg)\n";
    std::cout << "  Order Exec/Price(C):        " << state.ns_C / 1e9
              << " s  (" << avg_ns(state.ns_C, state.oep_count) << " ns avg)\n";
    std::cout << "  Order Cancel (X):           " << state.ns_X / 1e9
              << " s  (" << avg_ns(state.ns_X, state.oc_count)  << " ns avg)\n";
    std::cout << "  Order Delete (D):           " << state.ns_D / 1e9
              << " s  (" << avg_ns(state.ns_D, state.od_count)  << " ns avg)\n";
    std::cout << "  Order Replace (U):          " << state.ns_U / 1e9
              << " s  (" << avg_ns(state.ns_U, state.orp_count) << " ns avg)\n";
    std::cout << "  Other:                      " << state.ns_other / 1e9 << " s\n";

    std::cout << "\n Case D breakdown (ns avg per successful lookup)\n";
    std::cout << "  parse:         " << avg_ns(state.ns_D_parse,        state.d_calls_with_lookup) << " ns\n";
    std::cout << "  orders.find:   " << avg_ns(state.ns_D_orders_find,  state.d_calls_with_lookup) << " ns\n";
    std::cout << "  book.find:     " << avg_ns(state.ns_D_book_find,    state.d_calls_with_lookup) << " ns\n";
    std::cout << "  levels op:     " << avg_ns(state.ns_D_levels_op,    state.d_calls_with_lookup) << " ns\n";
    std::cout << "  orders.erase:  " << avg_ns(state.ns_D_orders_erase, state.d_calls_with_lookup) << " ns\n";
    std::cout << "  total:         "
              << avg_ns(state.ns_D_parse + state.ns_D_orders_find + state.ns_D_book_find +
                        state.ns_D_levels_op + state.ns_D_orders_erase, state.d_calls_with_lookup)
              << " ns\n";

    std::cout << "\nTotal Performance          " << "\n\n";
    std::cout << "Wall time:                   " << elapsed_sec << " s\n";
    std::cout << "Messages/sec:                " << (tm_count / elapsed_sec) / 1e6 << " M\n";

    std::cout << "\nAddOrder latency distribution" << "\n\n";
    std::cout << "  P50:  " << state.hist_A.percentile(0.50)  << " ns\n";
    std::cout << "  P90:  " << state.hist_A.percentile(0.90)  << " ns\n";
    std::cout << "  P99:  " << state.hist_A.percentile(0.99)  << " ns\n";
    std::cout << "  P99.9:" << state.hist_A.percentile(0.999) << " ns\n";
    std::cout << "  Max:  " << state.hist_A.max               << " ns\n";
    std::cout << "  Avg:  " << (state.hist_A.count == 0 ? 0 : state.hist_A.sum / state.hist_A.count) << " ns\n";

    return 0;
}
