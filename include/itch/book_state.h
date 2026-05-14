#pragma once

#include "itch/book.h"
#include "itch/event.h"
#include "itch/histogram.h"
#include "robin_hood/robin_hood.h"

#include <cstdint>
#include <unordered_map>

// All state owned by the consumer side (book + orders + counters + timing)
struct BookState {
    // Core data structures
    robin_hood::unordered_map<uint64_t, Order> orders;
    std::unordered_map<uint64_t, PriceLevels>  book;

    // Per-message counters
    uint64_t se_count    = 0;   // 'S' SystemEvent
    uint64_t sd_count    = 0;   // 'R' StockDirectory
    uint64_t sta_count   = 0;   // 'H' StockTradingAction
    uint64_t rs_count    = 0;   // 'Y' RegSHORestriction
    uint64_t mpp_count   = 0;   // 'L' MarketParticipantPosition
    uint64_t md_count    = 0;   // 'V' MWCBDeclineLevel
    uint64_t ms_count    = 0;   // 'W' MWCBStatus
    uint64_t ipo_count   = 0;   // 'K' IPOQuotingPeriod
    uint64_t lac_count   = 0;   // 'J' LULDAuctionCollar
    uint64_t oh_count    = 0;   // 'h' OperationalHalt
    uint64_t ao_count    = 0;   // 'A' AddOrder
    uint64_t aom_count   = 0;   // 'F' AddOrderMPID
    uint64_t oe_count    = 0;   // 'E' OrderExecuted
    uint64_t oep_count   = 0;   // 'C' OrderExecutedWithPrice
    uint64_t oc_count    = 0;   // 'X' OrderCancel
    uint64_t od_count    = 0;   // 'D' OrderDelete
    uint64_t orp_count   = 0;   // 'U' OrderReplace
    uint64_t t_count     = 0;   // 'P' TradeMessage
    uint64_t ct_count    = 0;   // 'Q' CrossTrade
    uint64_t bt_count    = 0;   // 'B' BrokenTrade
    uint64_t noii_count  = 0;   // 'I' NOII
    uint64_t rpii_count  = 0;   // 'N' RPII
    uint64_t dlcr_count  = 0;   // 'O' DLCRPriceDiscovery
    uint64_t unk_count   = 0;   // unknown

    uint64_t peak_orders = 0;

    // Per-case timing accumulators
    uint64_t ns_A = 0, ns_F = 0, ns_E = 0, ns_C = 0,
             ns_X = 0, ns_D = 0, ns_U = 0, ns_other = 0;

    // Case 'D' diagnostic
    uint64_t ns_D_parse        = 0;
    uint64_t ns_D_orders_find  = 0;
    uint64_t ns_D_book_find    = 0;
    uint64_t ns_D_levels_op    = 0;
    uint64_t ns_D_orders_erase = 0;
    uint64_t d_calls_with_lookup = 0;

    // Case 'A' latency histogram
    Histogram hist_A;

    // Snapshot tracking
    bool snap_open_taken  = false;
    bool snap_lunch_taken = false;
    bool snap_close_taken = false;
};

// Apply a parsed event to the book state
//   ev      - the parsed message
//   msg_ts  - the message timestamp (nanoseconds since midnight)
//   s       - the consumer-side state to mutate
void apply_event(const Event& ev, uint64_t msg_ts, BookState& s);
