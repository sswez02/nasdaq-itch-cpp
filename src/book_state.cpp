#include "itch/book_state.h"

#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>


void print_top_of_book(const char* symbol_chars,
                       const std::unordered_map<uint64_t, PriceLevels>& book,
                       int depth);

namespace {
inline uint64_t dur_ns(std::chrono::steady_clock::time_point a,
                       std::chrono::steady_clock::time_point b) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(b - a).count();
}

constexpr uint64_t snap_open  = 10ULL * 3600ULL * 1'000'000'000ULL;                     // 10:00 AM
constexpr uint64_t snap_lunch = 12ULL * 3600ULL * 1'000'000'000ULL;                     // 12:00 PM
constexpr uint64_t snap_close = (15ULL * 3600ULL + 30ULL * 60ULL) * 1'000'000'000ULL;   // 3:30 PM
}

void apply_event(const Event& ev, uint64_t msg_ts, BookState& s) {
    auto case_start = std::chrono::steady_clock::now();
    char type = ev.type;

    switch (type) {
        case 'S': ++s.se_count;   break;
        case 'R': ++s.sd_count;   break;
        case 'H': ++s.sta_count;  break;
        case 'Y': ++s.rs_count;   break;
        case 'L': ++s.mpp_count;  break;
        case 'V': ++s.md_count;   break;
        case 'W': ++s.ms_count;   break;
        case 'K': ++s.ipo_count;  break;
        case 'J': ++s.lac_count;  break;
        case 'h': ++s.oh_count;   break;

        case 'A': {
            auto t0 = std::chrono::steady_clock::now();
            ++s.ao_count;
            const AddOrder& ao = ev.ao;

            Order ord;
            std::memcpy(ord.stock, ao.stock, 8);
            ord.side   = ao.side;
            ord.shares = ao.shares;
            ord.price  = ao.price;
            s.orders[ao.order_ref] = ord;

            uint64_t sym;
            std::memcpy(&sym, ord.stock, 8);
            PriceLevels& levels = s.book[sym];
            if (ord.side == 'B') {
                levels.bids[ord.price] += ord.shares;
            } else {
                levels.asks[ord.price] += ord.shares;
            }

            auto t1 = std::chrono::steady_clock::now();
            uint64_t ns = dur_ns(t0, t1);
            s.hist_A.record(ns);
            s.ns_A += ns;
            break;
        }

        case 'F': {
            ++s.aom_count;
            const AddOrderMPID& aom = ev.aom;

            Order ord;
            std::memcpy(ord.stock, aom.stock, 8);
            ord.side   = aom.side;
            ord.shares = aom.shares;
            ord.price  = aom.price;
            s.orders[aom.order_ref] = ord;

            uint64_t sym;
            std::memcpy(&sym, ord.stock, 8);
            PriceLevels& levels = s.book[sym];
            if (ord.side == 'B') {
                levels.bids[ord.price] += ord.shares;
            } else {
                levels.asks[ord.price] += ord.shares;
            }
            break;
        }

        case 'E': {
            ++s.oe_count;
            const OrderExecuted& oe = ev.oe;
            auto it = s.orders.find(oe.order_ref);
            if (it != s.orders.end()) {
                Order& ord = it->second;

                // Figure out how many shares actually come off the book
                uint32_t removed = (oe.executed_shares >= ord.shares)
                                ? ord.shares
                                : oe.executed_shares;

                // Update the price level book
                uint64_t sym;
                std::memcpy(&sym, ord.stock, 8);
                PriceLevels& levels = s.book[sym];
                if (ord.side == 'B') {
                    levels.bids[ord.price] -= removed;
                    if (levels.bids[ord.price] == 0) levels.bids.erase(ord.price);
                } else {
                    levels.asks[ord.price] -= removed;
                    if (levels.asks[ord.price] == 0) levels.asks.erase(ord.price);
                }

                if (oe.executed_shares >= ord.shares) {
                    s.orders.erase(it);
                } else {
                    ord.shares -= oe.executed_shares;
                }
            }
            break;
        }

        case 'C': {
            ++s.oep_count;
            const OrderExecutedWithPrice& oep = ev.oep;
            auto it = s.orders.find(oep.order_ref);
            if (it != s.orders.end()) {
                Order& ord = it->second;

                uint32_t removed = (oep.executed_shares >= ord.shares)
                                ? ord.shares
                                : oep.executed_shares;

                uint64_t sym;
                std::memcpy(&sym, ord.stock, 8);
                PriceLevels& levels = s.book[sym];
                if (ord.side == 'B') {
                    levels.bids[ord.price] -= removed;
                    if (levels.bids[ord.price] == 0) levels.bids.erase(ord.price);
                } else {
                    levels.asks[ord.price] -= removed;
                    if (levels.asks[ord.price] == 0) levels.asks.erase(ord.price);
                }

                if (oep.executed_shares >= ord.shares) {
                    s.orders.erase(it);
                } else {
                    ord.shares -= oep.executed_shares;
                }
            }
            break;
        }

        case 'X': {
            ++s.oc_count;
            const OrderCancel& oc = ev.oc;
            auto it = s.orders.find(oc.order_ref);
            if (it != s.orders.end()) {
                Order& ord = it->second;

                uint32_t removed = (oc.cancelled_shares >= ord.shares)
                                ? ord.shares
                                : oc.cancelled_shares;

                uint64_t sym;
                std::memcpy(&sym, ord.stock, 8);
                PriceLevels& levels = s.book[sym];
                if (ord.side == 'B') {
                    levels.bids[ord.price] -= removed;
                    if (levels.bids[ord.price] == 0) levels.bids.erase(ord.price);
                } else {
                    levels.asks[ord.price] -= removed;
                    if (levels.asks[ord.price] == 0) levels.asks.erase(ord.price);
                }

                if (removed >= ord.shares) {
                    s.orders.erase(it);
                } else {
                    ord.shares -= removed;
                }
            }
            break;
        }

        case 'D': {
            ++s.od_count;
            auto t0 = std::chrono::steady_clock::now();
            const OrderDelete& od = ev.od;
            auto t1 = std::chrono::steady_clock::now();

            auto it = s.orders.find(od.order_ref);
            auto t2 = std::chrono::steady_clock::now();

            if (it != s.orders.end()) {
                const Order& ord = it->second;
                uint64_t sym;
                std::memcpy(&sym, ord.stock, 8);
                PriceLevels& levels = s.book[sym];
                auto t3 = std::chrono::steady_clock::now();

                if (ord.side == 'B') {
                    levels.bids[ord.price] -= ord.shares;
                    if (levels.bids[ord.price] == 0) {
                        levels.bids.erase(ord.price);
                    }
                } else {
                    levels.asks[ord.price] -= ord.shares;
                    if (levels.asks[ord.price] == 0) {
                        levels.asks.erase(ord.price);
                    }
                }
                auto t4 = std::chrono::steady_clock::now();

                s.orders.erase(it);
                auto t5 = std::chrono::steady_clock::now();

                // Sub-timing for case 'D' diagnostic
                s.ns_D_parse        += dur_ns(t0, t1);
                s.ns_D_orders_find  += dur_ns(t1, t2);
                s.ns_D_book_find    += dur_ns(t2, t3);
                s.ns_D_levels_op    += dur_ns(t3, t4);
                s.ns_D_orders_erase += dur_ns(t4, t5);
                ++s.d_calls_with_lookup;    // count successful lookups for averaging
            }
            break;
        }

        case 'U': {
            ++s.orp_count;
            const OrderReplace& orp = ev.orp;
            auto it = s.orders.find(orp.original_order_ref);
            if (it != s.orders.end()) {
                Order& old_ord = it->second;

                // Remove the old order's shares from the price level book
                uint64_t sym;
                std::memcpy(&sym, old_ord.stock, 8);
                PriceLevels& levels = s.book[sym];
                if (old_ord.side == 'B') {
                    levels.bids[old_ord.price] -= old_ord.shares;
                    if (levels.bids[old_ord.price] == 0) levels.bids.erase(old_ord.price);
                } else {
                    levels.asks[old_ord.price] -= old_ord.shares;
                    if (levels.asks[old_ord.price] == 0) levels.asks.erase(old_ord.price);
                }

                // Build the new order, using symbol + side from old
                Order new_ord = old_ord;
                new_ord.shares = orp.shares;
                new_ord.price  = orp.price;

                // Add the new order's shares to the price level book
                if (new_ord.side == 'B') {
                    levels.bids[new_ord.price] += new_ord.shares;
                } else {
                    levels.asks[new_ord.price] += new_ord.shares;
                }

                // Update the order map
                s.orders.erase(it);
                s.orders[orp.new_order_ref] = new_ord;
            }
            break;
        }

        case 'P': ++s.t_count;    break;
        case 'Q': ++s.ct_count;   break;
        case 'B': ++s.bt_count;   break;
        case 'I': ++s.noii_count; break;
        case 'N': ++s.rpii_count; break;
        case 'O': ++s.dlcr_count; break;
        default:  ++s.unk_count;  break;
    }

    // Per-case timing: every case body runs through this. Case 'A' was
    // already timed inline (see histogram inside the case) but the others
    // get their elapsed time bucketed below. ns_other catches all the
    // pure counter cases (S, R, H, Y, L, V, W, K, J, h, P, Q, B, I, N, O).
    auto case_end = std::chrono::steady_clock::now();
    uint64_t case_ns = dur_ns(case_start, case_end);

    switch (type) {
        case 'A': break;   // already accounted for inside the case
        case 'F': s.ns_F     += case_ns; break;
        case 'E': s.ns_E     += case_ns; break;
        case 'C': s.ns_C     += case_ns; break;
        case 'X': s.ns_X     += case_ns; break;
        case 'D': s.ns_D     += case_ns; break;
        case 'U': s.ns_U     += case_ns; break;
        default:  s.ns_other += case_ns; break;
    }

    // Snapshot: print AAPL's top prices
    if (msg_ts != 0) {
        if (!s.snap_open_taken && msg_ts >= snap_open) {
            std::cout << "\n--- AAPL snapshot at 10:00 AM ---\n";
            print_top_of_book("AAPL    ", s.book, 5);
            s.snap_open_taken = true;
        }
        if (!s.snap_lunch_taken && msg_ts >= snap_lunch) {
            std::cout << "\n--- AAPL snapshot at 12:00 PM ---\n";
            print_top_of_book("AAPL    ", s.book, 5);
            s.snap_lunch_taken = true;
        }
        if (!s.snap_close_taken && msg_ts >= snap_close) {
            std::cout << "\n--- AAPL snapshot at 3:30 PM ---\n";
            print_top_of_book("AAPL    ", s.book, 5);
            s.snap_close_taken = true;
        }
    }
}
