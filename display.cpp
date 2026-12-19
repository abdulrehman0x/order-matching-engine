#include "market.h"

#include <iomanip>
#include <iostream>
#include <string>

void printMarketOverview(const Asset* assets, int count) {
    std::cout << "\n========================================================================\n";
    std::cout << " LIVE MARKET WATCHLIST (20 ASSETS | COMMODITIES, CRYPTO, STOCKS, INDICES)\n";
    std::cout << "========================================================================\n";
    std::cout << std::left << std::setw(8) << "TICKER"
              << std::setw(12) << "CATEGORY"
              << std::right << std::setw(12) << "PRICE"
              << std::setw(11) << "DELTA"
              << std::setw(7) << "BIDS"
              << std::setw(7) << "ASKS"
              << std::setw(12) << "LAT(us)" << '\n';
    std::cout << "------------------------------------------------------------------------\n";

    std::cout << std::fixed << std::setprecision(2);
    for (int i = 0; i < count; ++i) {
        const Asset* a = &assets[i];
        double diff = a->price - a->prevPrice;
        std::cout << std::left << std::setw(8) << a->symbol
                  << std::setw(12) << a->category
                  << std::right << std::setw(12) << a->price
                  << std::showpos << std::setw(11) << diff << std::noshowpos
                  << std::setw(7) << a->bidCount
                  << std::setw(7) << a->askCount
                  << std::setw(12) << a->lastLatencyUs << '\n';
    }
}

void printBookAndStats(const Asset* a) {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n--- " << a->symbol << " (" << a->category << ") | Last: " << a->price << " ---\n";

    // Best bid / best ask are the LAST elements of each array.
    if (a->bidCount > 0) {
        const Order& b = a->bids[a->bidCount - 1];
        std::cout << "Best Bid: " << b.price << " (x" << b.qty << ")";
    } else {
        std::cout << "Best Bid: NONE";
    }
    std::cout << "  |  ";
    if (a->askCount > 0) {
        const Order& s = a->asks[a->askCount - 1];
        std::cout << "Best Ask: " << s.price << " (x" << s.qty << ")";
    } else {
        std::cout << "Best Ask: NONE";
    }
    if (a->bidCount > 0 && a->askCount > 0) {
        std::cout << "  |  Spread: " << (a->asks[a->askCount - 1].price - a->bids[a->bidCount - 1].price);
    }
    std::cout << '\n';

    double vwap = (a->totalExecQty > 0) ? (a->totalExecValue / a->totalExecQty) : a->price;
    std::cout << "Trades: " << a->tradeCount << " | Volume: " << a->totalExecQty
              << " | VWAP: " << vwap
              << " | Last Match Time: " << a->lastLatencyUs << " us\n\n";

    int rows = (a->bidCount > a->askCount) ? a->bidCount : a->askCount;
    if (rows > 8) rows = 8;

    std::cout << std::right;
    std::cout << std::setw(5) << "ID" << std::setw(8) << "QTY" << std::setw(11) << "PRICE"
              << " | " << std::setw(5) << "ID" << std::setw(8) << "QTY" << std::setw(11) << "PRICE" << '\n';
    std::cout << "      BIDS (best first)   |       ASKS (best first)\n";
    std::cout << "------------------------+-------------------------\n";
    for (int i = 0; i < rows; ++i) {
        if (i < a->bidCount) {
            const Order& b = a->bids[a->bidCount - 1 - i];   // walk from the best end
            std::cout << std::setw(5) << b.id << std::setw(8) << b.qty << std::setw(11) << b.price;
        } else {
            std::cout << std::string(24, ' ');
        }
        std::cout << " | ";
        if (i < a->askCount) {
            const Order& s = a->asks[a->askCount - 1 - i];
            std::cout << std::setw(5) << s.id << std::setw(8) << s.qty << std::setw(11) << s.price;
        }
        std::cout << '\n';
    }

    int startTrade = (a->tradeCount > 5) ? (a->tradeCount - 5) : 0;
    std::cout << "\nRecent Trades:\n";
    if (a->tradeCount == 0) {
        std::cout << "  (none yet)\n";
    } else {
        for (int i = startTrade; i < a->tradeCount; ++i) {
            const Trade& t = a->trades[i % MAX_TRADES];
            std::cout << "  #" << t.seq << "  " << t.qty << " @ " << t.price
                      << " [Buy #" << t.buyId << " / Sell #" << t.sellId << "]\n";
        }
    }
}
