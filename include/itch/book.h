#pragma once

#include <cstdint>
#include "robin_hood/robin_hood.h"

// Per-order state tracked in the live order map
struct Order {
    char     stock[8];
    char     side;     // 'B' or 'S'
    uint32_t shares;   // current remaining shares
    uint32_t price;
};

// One symbol's bid and ask price levels
// unordered_map::map sorted at print time
struct PriceLevels {
    robin_hood::unordered_map<uint32_t, uint64_t> bids;
    robin_hood::unordered_map<uint32_t, uint64_t> asks;
};
