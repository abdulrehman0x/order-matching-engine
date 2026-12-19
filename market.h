#pragma once

#include <string>

const int NUM_ASSETS = 20;
const int MAX_BOOK_ORDERS = 256;   // per side
const int MAX_TRADES = 1024;       // trade history is a circular buffer

enum Side { BUY, SELL };
enum OrderType { LIMIT, MARKET };

// Fields ordered big -> small so the compiler adds no padding (24 bytes).
struct Order {
    double price;
    int id;
    int qty;
    Side side;
    OrderType type;
};

struct Trade {
    double price;
    int buyId;
    int sellId;
    int qty;
    int seq;
};

// BOOK LAYOUT (important for speed):
//   bids[] is sorted LOW -> HIGH, so the BEST bid is the LAST element.
//   asks[] is sorted HIGH -> LOW, so the BEST ask is the LAST element.
// Matching always takes the last element, so removing it is just --count
// (no shifting of the whole array).
struct Asset {
    std::string symbol;
    std::string category;
    double price;
    double prevPrice;
    double tickSize;
    Order bids[MAX_BOOK_ORDERS];
    int bidCount;
    Order asks[MAX_BOOK_ORDERS];
    int askCount;
    Trade trades[MAX_TRADES];   // circular: trade n is stored at trades[n % MAX_TRADES]
    int tradeCount;             // TOTAL trades ever made (not capped)
    long long totalExecQty;
    double totalExecValue;
    double lastLatencyUs;
};

// Helpers & Simulator (simulator.cpp)
std::string toUpperCopy(const std::string& s);
int findAssetIndex(Asset* assets, int count, const std::string& rawSymbol);
double roundToTick(double price, double tick);
void tickMarketPrices(Asset* assets, int count);
void seedInitialBook(Asset* assets, int count, int& nextOrderId, int& seq);
void runStressBurst(Asset* assets, int count, int totalOrders, int& nextOrderId, int& seq);
void watchLiveMarket(Asset* assets, int count, int ticks, int& nextOrderId, int& seq);

// Matching Engine (engine.cpp)
void removeOrderAt(Order* book, int& count, int index);
bool insertIntoBook(Order* book, int& count, Side side, const Order& incoming);
void recordTrade(Asset* asset, int buyId, int sellId, double price, int qty, int& seq);
void matchOrder(Asset* asset, Order& incoming, int& seq);
int submitOrder(Asset* asset, Side side, OrderType type, double price, int qty,
                int& nextOrderId, int& seq, bool quiet);
bool cancelOrder(Asset* asset, int orderId);

// Display & Stats (display.cpp)
void printMarketOverview(const Asset* assets, int count);
void printBookAndStats(const Asset* a);
