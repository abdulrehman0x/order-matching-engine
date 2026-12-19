#include "market.h"
#include <chrono>
#include <iomanip>
#include <iostream>

// Only used by cancel now (matching removes the last element with --count).
void removeOrderAt(Order* book, int& count, int index) {
    if (index < 0 || index >= count) return;
    for (int i = index; i < count - 1; ++i) {
        book[i] = book[i + 1];
    }
    --count;
}

// Returns false if the book side is full. NO printing here (printing is slow
// and would ruin latency numbers); the caller decides what to tell the user.
bool insertIntoBook(Order* book, int& count, Side side, const Order& incoming) {
    if (count >= MAX_BOOK_ORDERS) return false;

    // Start at the best end (the back) and walk toward worse prices.
    // Orders usually land near the best price, so this loop is very short.
    // Stopping at "strictly better" keeps time priority: a new order goes
    // BEHIND older orders with the same price.
    int pos = count;
    if (side == BUY) {
        while (pos > 0 && book[pos - 1].price >= incoming.price) --pos;
    } else {
        while (pos > 0 && book[pos - 1].price <= incoming.price) --pos;
    }

    for (int i = count; i > pos; --i) {
        book[i] = book[i - 1];
    }
    book[pos] = incoming;
    ++count;
    return true;
}

void recordTrade(Asset* asset, int buyId, int sellId, double price, int qty, int& seq) {
    Trade* tr = &asset->trades[asset->tradeCount % MAX_TRADES];  // circular buffer
    tr->buyId = buyId;
    tr->sellId = sellId;
    tr->price = price;
    tr->qty = qty;
    tr->seq = ++seq;
    ++asset->tradeCount;

    asset->totalExecQty += qty;
    asset->totalExecValue += price * qty;
    asset->prevPrice = asset->price;
    asset->price = price;
}

// Matches only. Resting the leftover is done in submitOrder.
void matchOrder(Asset* asset, Order& incoming, int& seq) {
    if (incoming.side == BUY) {
        while (incoming.qty > 0 && asset->askCount > 0) {
            Order& bestAsk = asset->asks[asset->askCount - 1];
            if (incoming.type == LIMIT && bestAsk.price > incoming.price) break;

            int fillQty = (incoming.qty < bestAsk.qty) ? incoming.qty : bestAsk.qty;
            incoming.qty -= fillQty;
            bestAsk.qty -= fillQty;
            recordTrade(asset, incoming.id, bestAsk.id, bestAsk.price, fillQty, seq);

            if (bestAsk.qty == 0) --asset->askCount;   // O(1) removal
        }
    } else {
        while (incoming.qty > 0 && asset->bidCount > 0) {
            Order& bestBid = asset->bids[asset->bidCount - 1];
            if (incoming.type == LIMIT && bestBid.price < incoming.price) break;

            int fillQty = (incoming.qty < bestBid.qty) ? incoming.qty : bestBid.qty;
            incoming.qty -= fillQty;
            bestBid.qty -= fillQty;
            recordTrade(asset, bestBid.id, incoming.id, bestBid.price, fillQty, seq);

            if (bestBid.qty == 0) --asset->bidCount;   // O(1) removal
        }
    }
}

int submitOrder(Asset* asset, Side side, OrderType type, double price, int qty,
                int& nextOrderId, int& seq, bool quiet) {
    int tradesBefore = asset->tradeCount;

    auto t0 = std::chrono::steady_clock::now();

    Order ord;
    ord.id = nextOrderId++;
    ord.side = side;
    ord.type = type;
    ord.price = (type == MARKET) ? -1.0 : roundToTick(price, asset->tickSize);
    ord.qty = qty;

    matchOrder(asset, ord, seq);

    bool bookFull = false;
    if (ord.qty > 0 && type == LIMIT) {
        bool ok = (side == BUY) ? insertIntoBook(asset->bids, asset->bidCount, BUY, ord)
                                : insertIntoBook(asset->asks, asset->askCount, SELL, ord);
        bookFull = !ok;
    }

    auto t1 = std::chrono::steady_clock::now();   // stop the clock BEFORE any printing
    std::chrono::duration<double, std::micro> elapsed = t1 - t0;
    asset->lastLatencyUs = elapsed.count();

    if (!quiet) {
        for (int i = tradesBefore; i < asset->tradeCount; ++i) {
            const Trade& t = asset->trades[i % MAX_TRADES];
            std::cout << "[FILL] " << asset->symbol << " " << t.qty << " @ "
                      << std::fixed << std::setprecision(2) << t.price
                      << " (Buy #" << t.buyId << " vs Sell #" << t.sellId << ")\n";
        }
        std::cout << "Order #" << ord.id << " processed in "
                  << std::fixed << std::setprecision(2) << asset->lastLatencyUs << " us";
        if (type == LIMIT && ord.qty > 0 && !bookFull) {
            std::cout << " | Resting " << (side == BUY ? "BID " : "ASK ")
                      << ord.qty << " @ " << ord.price;
        }
        std::cout << '\n';
        if (bookFull) std::cout << "[Warn] Book side full - remaining " << ord.qty << " rejected.\n";
        if (type == MARKET && ord.qty > 0)
            std::cout << "[Info] No liquidity - " << ord.qty << " of market order cancelled.\n";
    }
    return ord.id;
}

bool cancelOrder(Asset* asset, int orderId) {
    for (int i = 0; i < asset->bidCount; ++i) {
        if (asset->bids[i].id == orderId) {
            removeOrderAt(asset->bids, asset->bidCount, i);
            return true;
        }
    }
    for (int i = 0; i < asset->askCount; ++i) {
        if (asset->asks[i].id == orderId) {
            removeOrderAt(asset->asks, asset->askCount, i);
            return true;
        }
    }
    return false;
}
