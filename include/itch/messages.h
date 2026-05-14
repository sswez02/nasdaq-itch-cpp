#pragma once

#include <cstdint>

// All structs ordered per ITCH 5.0 spec, sections 1.1 -> 1.8.

// 1.1 System Event Message
struct SystemEvent {                   // 'S' (12 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     event_code;
};

// 1.2.1 Stock Directory
struct StockDirectory {                // 'R' (39 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     stock[8];
    char     market_category;
    char     financial_status;
    uint32_t round_lot_size;
    char     round_lots_only;
    char     issue_classification;
    char     issue_sub_type[2];
    char     authenticity;
    char     short_sale_threshold;
    char     ipo_flag;
    char     luld_tier;
    char     etp_flag;
    uint32_t etp_leverage;
    char     inverse_indicator;
};

// 1.2.2 Stock Trading Action
struct StockTradingAction {            // 'H' (25 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     stock[8];
    char     trading_state;
    char     reserved;
    char     reason[4];
};

// 1.2.3 Reg SHO Restriction
struct RegSHORestriction {             // 'Y' (20 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     stock[8];
    char     reg_sho_action;
};

// 1.2.4 Market Participant Position
struct MarketParticipantPosition {     // 'L' (26 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     mpid[4];
    char     stock[8];
    char     primary_market_maker;
    char     market_maker_mode;
    char     market_participant_state;
};

// 1.2.5.1 MWCB Decline Level
struct MWCBDeclineLevel {              // 'V' (35 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t level_1;
    uint64_t level_2;
    uint64_t level_3;
};

// 1.2.5.2 MWCB Status
struct MWCBStatus {                    // 'W' (12 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     breached_level;
};

// 1.2.6 Quoting Period Update (IPO)
struct IPOQuotingPeriod {              // 'K' (28 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     stock[8];
    uint32_t ipo_release_time;
    char     ipo_release_qualifier;
    uint32_t ipo_price;
};

// 1.2.7 LULD Auction Collar
struct LULDAuctionCollar {             // 'J' (35 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     stock[8];
    uint32_t auction_collar_reference_price;
    uint32_t upper_auction_collar_price;
    uint32_t lower_auction_collar_price;
    uint32_t auction_collar_extension;
};

// 1.2.8 Operational Halt
struct OperationalHalt {               // 'h' (21 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     stock[8];
    char     market_code;
    char     operational_halt_action;
};

// 1.3.1 Add Order — No MPID Attribution
struct AddOrder {                      // 'A' (36 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t order_ref;
    char     side;
    uint32_t shares;
    char     stock[8];
    uint32_t price;
};

// 1.3.2 Add Order — With MPID Attribution
struct AddOrderMPID {                  // 'F' (40 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t order_ref;
    char     side;
    uint32_t shares;
    char     stock[8];
    uint32_t price;
    char     attribution[4];
};

// 1.4.1 Order Executed
struct OrderExecuted {                 // 'E' (31 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t order_ref;
    uint32_t executed_shares;
    uint64_t match_number;
};

// 1.4.2 Order Executed With Price
struct OrderExecutedWithPrice {        // 'C' (36 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t order_ref;
    uint32_t executed_shares;
    uint64_t match_number;
    char     printable;
    uint32_t execution_price;
};

// 1.4.3 Order Cancel
struct OrderCancel {                   // 'X' (23 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t order_ref;
    uint32_t cancelled_shares;
};

// 1.4.4 Order Delete
struct OrderDelete {                   // 'D' (19 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t order_ref;
};

// 1.4.5 Order Replace
struct OrderReplace {                  // 'U' (35 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t original_order_ref;
    uint64_t new_order_ref;
    uint32_t shares;
    uint32_t price;
};

// 1.5.1 Trade Message (Non-Cross)
struct TradeMessage {                  // 'P' (44 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t order_ref;
    char     side;
    uint32_t shares;
    char     stock[8];
    uint32_t price;
    uint64_t match_number;
};

// 1.5.2 Cross Trade
struct CrossTrade {                    // 'Q' (40 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t shares;
    char     stock[8];
    uint32_t cross_price;
    uint64_t match_number;
    char     cross_type;
};

// 1.5.3 Broken Trade
struct BrokenTrade {                   // 'B' (19 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t match_number;
};

// 1.6 Net Order Imbalance Indicator
struct NOII {                          // 'I' (50 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    uint64_t paired_shares;
    uint64_t imbalance_shares;
    char     imbalance_direction;
    char     stock[8];
    uint32_t far_price;
    uint32_t near_price;
    uint32_t current_reference_price;
    char     cross_type;
    char     price_variation_indicator;
};

// 1.7 Retail Price Improvement Indicator
struct RPII {                          // 'N' (20 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     stock[8];
    char     interest_flag;
};

// 1.8 Direct Listing with Capital Raise Price Discovery
struct DLCRPriceDiscovery {            // 'O' (48 bytes)
    char     message_type;
    uint16_t stock_locate;
    uint16_t tracking;
    uint64_t timestamp;
    char     stock[8];
    char     open_eligibility_status;
    uint32_t minimum_allowable_price;
    uint32_t maximum_allowable_price;
    uint32_t near_execution_price;
    uint64_t near_execution_time;
    uint32_t lower_price_range_collar;
    uint32_t upper_price_range_collar;
};
