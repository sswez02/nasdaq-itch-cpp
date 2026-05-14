#pragma once

#include "itch/messages.h"

struct Event {
    char type;
    union {
        SystemEvent                 se;
        StockDirectory              sd;
        StockTradingAction          sta;
        RegSHORestriction           rs;
        MarketParticipantPosition   mpp;
        MWCBDeclineLevel            md;
        MWCBStatus                  ms;
        IPOQuotingPeriod            ipo;
        LULDAuctionCollar           lac;
        OperationalHalt             oh;
        AddOrder                    ao;
        AddOrderMPID                aom;
        OrderExecuted               oe;
        OrderExecutedWithPrice      oep;
        OrderCancel                 oc;
        OrderDelete                 od;
        OrderReplace                orp;
        TradeMessage                tm;
        CrossTrade                  ct;
        BrokenTrade                 bt;
        NOII                        noii;
        RPII                        rpii;
        DLCRPriceDiscovery          dlcr;
    };
};

Event parse_event(const uint8_t* msg);
