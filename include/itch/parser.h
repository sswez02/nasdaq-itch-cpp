#pragma once

#include <cstdint>
#include "itch/messages.h"

// Each parse_* function takes a pointer to the start of a message body
// (past the 2-byte length prefix) and returns the populated struct
//
// Implementations are in src/parser.cpp

SystemEvent               parse_system_event(const uint8_t* p);
StockDirectory            parse_stock_directory(const uint8_t* p);
StockTradingAction        parse_stock_trading_action(const uint8_t* p);
RegSHORestriction         parse_reg_sho(const uint8_t* p);
MarketParticipantPosition parse_mpp(const uint8_t* p);
MWCBDeclineLevel          parse_mwcb_decline(const uint8_t* p);
MWCBStatus                parse_mwcb_status(const uint8_t* p);
IPOQuotingPeriod          parse_ipo_quoting(const uint8_t* p);
LULDAuctionCollar         parse_luld_collar(const uint8_t* p);
OperationalHalt           parse_operational_halt(const uint8_t* p);
AddOrder                  parse_add_order(const uint8_t* p);
AddOrderMPID              parse_add_order_mpid(const uint8_t* p);
OrderExecuted             parse_order_executed(const uint8_t* p);
OrderExecutedWithPrice    parse_order_executed_with_price(const uint8_t* p);
OrderCancel               parse_order_cancel(const uint8_t* p);
OrderDelete               parse_order_delete(const uint8_t* p);
OrderReplace              parse_order_replace(const uint8_t* p);
TradeMessage              parse_trade_message(const uint8_t* p);
CrossTrade                parse_cross_trade(const uint8_t* p);
BrokenTrade               parse_broken_trade(const uint8_t* p);
NOII                      parse_noii(const uint8_t* p);
RPII                      parse_rpii(const uint8_t* p);
DLCRPriceDiscovery        parse_dlcr(const uint8_t* p);
