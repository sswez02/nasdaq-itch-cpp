#include "itch/parser.h"
#include "itch/reader.h"

#include <cstring>

SystemEvent parse_system_event(const uint8_t* p) {
    SystemEvent se;
    se.message_type = p[0];
    se.stock_locate = read_be16(p + 1);
    se.tracking     = read_be16(p + 3);
    se.timestamp    = read_be48(p + 5);
    se.event_code   = p[11];
    return se;
}

StockDirectory parse_stock_directory(const uint8_t* p) {
    StockDirectory sd;
    sd.message_type         = p[0];
    sd.stock_locate         = read_be16(p + 1);
    sd.tracking             = read_be16(p + 3);
    sd.timestamp            = read_be48(p + 5);
    std::memcpy(sd.stock, p + 11, 8);
    sd.market_category      = p[19];
    sd.financial_status     = p[20];
    sd.round_lot_size       = read_be32(p + 21);
    sd.round_lots_only      = p[25];
    sd.issue_classification = p[26];
    std::memcpy(sd.issue_sub_type, p + 27, 2);
    sd.authenticity         = p[29];
    sd.short_sale_threshold = p[30];
    sd.ipo_flag             = p[31];
    sd.luld_tier            = p[32];
    sd.etp_flag             = p[33];
    sd.etp_leverage         = read_be32(p + 34);
    sd.inverse_indicator    = p[38];
    return sd;
}

StockTradingAction parse_stock_trading_action(const uint8_t* p) {
    StockTradingAction sta;
    sta.message_type  = p[0];
    sta.stock_locate  = read_be16(p + 1);
    sta.tracking      = read_be16(p + 3);
    sta.timestamp     = read_be48(p + 5);
    std::memcpy(sta.stock, p + 11, 8);
    sta.trading_state = p[19];
    sta.reserved      = p[20];
    std::memcpy(sta.reason, p + 21, 4);
    return sta;
}

RegSHORestriction parse_reg_sho(const uint8_t* p) {
    RegSHORestriction rs;
    rs.message_type   = p[0];
    rs.stock_locate   = read_be16(p + 1);
    rs.tracking       = read_be16(p + 3);
    rs.timestamp      = read_be48(p + 5);
    std::memcpy(rs.stock, p + 11, 8);
    rs.reg_sho_action = p[19];
    return rs;
}

MarketParticipantPosition parse_mpp(const uint8_t* p) {
    MarketParticipantPosition mpp;
    mpp.message_type             = p[0];
    mpp.stock_locate             = read_be16(p + 1);
    mpp.tracking                 = read_be16(p + 3);
    mpp.timestamp                = read_be48(p + 5);
    std::memcpy(mpp.mpid, p + 11, 4);
    std::memcpy(mpp.stock, p + 15, 8);
    mpp.primary_market_maker     = p[23];
    mpp.market_maker_mode        = p[24];
    mpp.market_participant_state = p[25];
    return mpp;
}

MWCBDeclineLevel parse_mwcb_decline(const uint8_t* p) {
    MWCBDeclineLevel md;
    md.message_type = p[0];
    md.stock_locate = read_be16(p + 1);
    md.tracking     = read_be16(p + 3);
    md.timestamp    = read_be48(p + 5);
    md.level_1      = read_be64(p + 11);
    md.level_2      = read_be64(p + 19);
    md.level_3      = read_be64(p + 27);
    return md;
}

MWCBStatus parse_mwcb_status(const uint8_t* p) {
    MWCBStatus ms;
    ms.message_type   = p[0];
    ms.stock_locate   = read_be16(p + 1);
    ms.tracking       = read_be16(p + 3);
    ms.timestamp      = read_be48(p + 5);
    ms.breached_level = p[11];
    return ms;
}

IPOQuotingPeriod parse_ipo_quoting(const uint8_t* p) {
    IPOQuotingPeriod ipo;
    ipo.message_type          = p[0];
    ipo.stock_locate          = read_be16(p + 1);
    ipo.tracking              = read_be16(p + 3);
    ipo.timestamp             = read_be48(p + 5);
    std::memcpy(ipo.stock, p + 11, 8);
    ipo.ipo_release_time      = read_be32(p + 19);
    ipo.ipo_release_qualifier = p[23];
    ipo.ipo_price             = read_be32(p + 24);
    return ipo;
}

LULDAuctionCollar parse_luld_collar(const uint8_t* p) {
    LULDAuctionCollar lac;
    lac.message_type                   = p[0];
    lac.stock_locate                   = read_be16(p + 1);
    lac.tracking                       = read_be16(p + 3);
    lac.timestamp                      = read_be48(p + 5);
    std::memcpy(lac.stock, p + 11, 8);
    lac.auction_collar_reference_price = read_be32(p + 19);
    lac.upper_auction_collar_price     = read_be32(p + 23);
    lac.lower_auction_collar_price     = read_be32(p + 27);
    lac.auction_collar_extension       = read_be32(p + 31);
    return lac;
}

OperationalHalt parse_operational_halt(const uint8_t* p) {
    OperationalHalt oh;
    oh.message_type            = p[0];
    oh.stock_locate            = read_be16(p + 1);
    oh.tracking                = read_be16(p + 3);
    oh.timestamp               = read_be48(p + 5);
    std::memcpy(oh.stock, p + 11, 8);
    oh.market_code             = p[19];
    oh.operational_halt_action = p[20];
    return oh;
}

AddOrder parse_add_order(const uint8_t* p) {
    AddOrder ao;
    ao.message_type = p[0];
    ao.stock_locate = read_be16(p + 1);
    ao.tracking     = read_be16(p + 3);
    ao.timestamp    = read_be48(p + 5);
    ao.order_ref    = read_be64(p + 11);
    ao.side         = p[19];
    ao.shares       = read_be32(p + 20);
    std::memcpy(ao.stock, p + 24, 8);
    ao.price        = read_be32(p + 32);
    return ao;
}

AddOrderMPID parse_add_order_mpid(const uint8_t* p) {
    AddOrderMPID aom;
    aom.message_type = p[0];
    aom.stock_locate = read_be16(p + 1);
    aom.tracking     = read_be16(p + 3);
    aom.timestamp    = read_be48(p + 5);
    aom.order_ref    = read_be64(p + 11);
    aom.side         = p[19];
    aom.shares       = read_be32(p + 20);
    std::memcpy(aom.stock, p + 24, 8);
    aom.price        = read_be32(p + 32);
    std::memcpy(aom.attribution, p + 36, 4);
    return aom;
}

OrderExecuted parse_order_executed(const uint8_t* p) {
    OrderExecuted oe;
    oe.message_type    = p[0];
    oe.stock_locate    = read_be16(p + 1);
    oe.tracking        = read_be16(p + 3);
    oe.timestamp       = read_be48(p + 5);
    oe.order_ref       = read_be64(p + 11);
    oe.executed_shares = read_be32(p + 19);
    oe.match_number    = read_be64(p + 23);
    return oe;
}

OrderExecutedWithPrice parse_order_executed_with_price(const uint8_t* p) {
    OrderExecutedWithPrice oep;
    oep.message_type    = p[0];
    oep.stock_locate    = read_be16(p + 1);
    oep.tracking        = read_be16(p + 3);
    oep.timestamp       = read_be48(p + 5);
    oep.order_ref       = read_be64(p + 11);
    oep.executed_shares = read_be32(p + 19);
    oep.match_number    = read_be64(p + 23);
    oep.printable       = p[31];
    oep.execution_price = read_be32(p + 32);
    return oep;
}

OrderCancel parse_order_cancel(const uint8_t* p) {
    OrderCancel oc;
    oc.message_type     = p[0];
    oc.stock_locate     = read_be16(p + 1);
    oc.tracking         = read_be16(p + 3);
    oc.timestamp        = read_be48(p + 5);
    oc.order_ref        = read_be64(p + 11);
    oc.cancelled_shares = read_be32(p + 19);
    return oc;
}

OrderDelete parse_order_delete(const uint8_t* p) {
    OrderDelete od;
    od.message_type = p[0];
    od.stock_locate = read_be16(p + 1);
    od.tracking     = read_be16(p + 3);
    od.timestamp    = read_be48(p + 5);
    od.order_ref    = read_be64(p + 11);
    return od;
}

OrderReplace parse_order_replace(const uint8_t* p) {
    OrderReplace orp;
    orp.message_type       = p[0];
    orp.stock_locate       = read_be16(p + 1);
    orp.tracking           = read_be16(p + 3);
    orp.timestamp          = read_be48(p + 5);
    orp.original_order_ref = read_be64(p + 11);
    orp.new_order_ref      = read_be64(p + 19);
    orp.shares             = read_be32(p + 27);
    orp.price              = read_be32(p + 31);
    return orp;
}

TradeMessage parse_trade_message(const uint8_t* p) {
    TradeMessage tm;
    tm.message_type = p[0];
    tm.stock_locate = read_be16(p + 1);
    tm.tracking     = read_be16(p + 3);
    tm.timestamp    = read_be48(p + 5);
    tm.order_ref    = read_be64(p + 11);
    tm.side         = p[19];
    tm.shares       = read_be32(p + 20);
    std::memcpy(tm.stock, p + 24, 8);
    tm.price        = read_be32(p + 32);
    tm.match_number = read_be64(p + 36);
    return tm;
}

CrossTrade parse_cross_trade(const uint8_t* p) {
    CrossTrade ct;
    ct.message_type = p[0];
    ct.stock_locate = read_be16(p + 1);
    ct.tracking     = read_be16(p + 3);
    ct.timestamp    = read_be48(p + 5);
    ct.shares       = read_be64(p + 11);
    std::memcpy(ct.stock, p + 19, 8);
    ct.cross_price  = read_be32(p + 27);
    ct.match_number = read_be64(p + 31);
    ct.cross_type   = p[39];
    return ct;
}

BrokenTrade parse_broken_trade(const uint8_t* p) {
    BrokenTrade bt;
    bt.message_type = p[0];
    bt.stock_locate = read_be16(p + 1);
    bt.tracking     = read_be16(p + 3);
    bt.timestamp    = read_be48(p + 5);
    bt.match_number = read_be64(p + 11);
    return bt;
}

NOII parse_noii(const uint8_t* p) {
    NOII noii;
    noii.message_type              = p[0];
    noii.stock_locate              = read_be16(p + 1);
    noii.tracking                  = read_be16(p + 3);
    noii.timestamp                 = read_be48(p + 5);
    noii.paired_shares             = read_be64(p + 11);
    noii.imbalance_shares          = read_be64(p + 19);
    noii.imbalance_direction       = p[27];
    std::memcpy(noii.stock, p + 28, 8);
    noii.far_price                 = read_be32(p + 36);
    noii.near_price                = read_be32(p + 40);
    noii.current_reference_price   = read_be32(p + 44);
    noii.cross_type                = p[48];
    noii.price_variation_indicator = p[49];
    return noii;
}

RPII parse_rpii(const uint8_t* p) {
    RPII rpii;
    rpii.message_type  = p[0];
    rpii.stock_locate  = read_be16(p + 1);
    rpii.tracking      = read_be16(p + 3);
    rpii.timestamp     = read_be48(p + 5);
    std::memcpy(rpii.stock, p + 11, 8);
    rpii.interest_flag = p[19];
    return rpii;
}

DLCRPriceDiscovery parse_dlcr(const uint8_t* p) {
    DLCRPriceDiscovery dlcr;
    dlcr.message_type             = p[0];
    dlcr.stock_locate             = read_be16(p + 1);
    dlcr.tracking                 = read_be16(p + 3);
    dlcr.timestamp                = read_be48(p + 5);
    std::memcpy(dlcr.stock, p + 11, 8);
    dlcr.open_eligibility_status  = p[19];
    dlcr.minimum_allowable_price  = read_be32(p + 20);
    dlcr.maximum_allowable_price  = read_be32(p + 24);
    dlcr.near_execution_price     = read_be32(p + 28);
    dlcr.near_execution_time      = read_be64(p + 32);
    dlcr.lower_price_range_collar = read_be32(p + 40);
    dlcr.upper_price_range_collar = read_be32(p + 44);
    return dlcr;
}
