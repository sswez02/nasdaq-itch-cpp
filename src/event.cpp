#include "itch/event.h"
#include "itch/parser.h"

Event parse_event(const uint8_t* msg) {
    Event ev;
    ev.type = msg[0];
    switch (ev.type) {
        case 'S': ev.se   = parse_system_event(msg);              break;
        case 'R': ev.sd   = parse_stock_directory(msg);           break;
        case 'H': ev.sta  = parse_stock_trading_action(msg);      break;
        case 'Y': ev.rs   = parse_reg_sho(msg);                   break;
        case 'L': ev.mpp  = parse_mpp(msg);                       break;
        case 'V': ev.md   = parse_mwcb_decline(msg);              break;
        case 'W': ev.ms   = parse_mwcb_status(msg);               break;
        case 'K': ev.ipo  = parse_ipo_quoting(msg);               break;
        case 'J': ev.lac  = parse_luld_collar(msg);               break;
        case 'h': ev.oh   = parse_operational_halt(msg);          break;
        case 'A': ev.ao   = parse_add_order(msg);                 break;
        case 'F': ev.aom  = parse_add_order_mpid(msg);            break;
        case 'E': ev.oe   = parse_order_executed(msg);            break;
        case 'C': ev.oep  = parse_order_executed_with_price(msg); break;
        case 'X': ev.oc   = parse_order_cancel(msg);              break;
        case 'D': ev.od   = parse_order_delete(msg);              break;
        case 'U': ev.orp  = parse_order_replace(msg);             break;
        case 'P': ev.tm   = parse_trade_message(msg);             break;
        case 'Q': ev.ct   = parse_cross_trade(msg);               break;
        case 'B': ev.bt   = parse_broken_trade(msg);              break;
        case 'I': ev.noii = parse_noii(msg);                      break;
        case 'N': ev.rpii = parse_rpii(msg);                      break;
        case 'O': ev.dlcr = parse_dlcr(msg);                      break;
        default: break;
    }
    return ev;
}
