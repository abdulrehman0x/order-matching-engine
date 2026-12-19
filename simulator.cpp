#include "market.h"

#include <cctype>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <thread>

std::string toUpperCopy(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(out[i])));
    }
    return out;
}

int findAssetIndex(Asset* assets, int count, const std::string& rawSymbol) {
    std::string target = toUpperCopy(rawSymbol);
    for (int i = 0; i < count; ++i) {
        if (assets[i].symbol == target) {
            return i;
        }
    }
    return -1;
}

double roundToTick(double price, double tick) {
    if (tick <= 0.0) return price;
    long long steps = static_cast<long long>(price / tick + 0.5);
    double snapped = steps * tick;
    return (snapped < tick) ? tick : snapped;
}

void tickMarketPrices(Asset* assets, int count) {
    for (int i = 0; i < count; ++i) {
        Asset* a = &assets[i];
        a->prevPrice = a->price;
        int step = (std::rand() % 9) - 4;
        double nextPrice = a->price + (step * a->tickSize);
        if (nextPrice < a->tickSize) {
            nextPrice = a->tickSize;
        }
        a->price = roundToTick(nextPrice, a->tickSize);
    }
}

void seedInitialBook(Asset* assets, int count, int& nextOrderId, int& seq) {
    for (int i = 0; i < count; ++i) {
        Asset* a = &assets[i];
        submitOrder(a, BUY, LIMIT, a->price - 2 * a->tickSize, 10, nextOrderId, seq, true);
        submitOrder(a, BUY, LIMIT, a->price - 4 * a->tickSize, 20, nextOrderId, seq, true);
        submitOrder(a, SELL, LIMIT, a->price + 2 * a->tickSize, 10, nextOrderId, seq, true);
        submitOrder(a, SELL, LIMIT, a->price + 4 * a->tickSize, 20, nextOrderId, seq, true);
    }
}

void runStressBurst(Asset* assets, int count, int totalOrders, int& nextOrderId, int& seq) {
    auto start = std::chrono::steady_clock::now();
    long long tradesBefore = 0;
    for (int i = 0; i < count; ++i) tradesBefore += assets[i].tradeCount;

    for (int k = 0; k < totalOrders; ++k) {
        int idx = std::rand() % count;
        Asset* a = &assets[idx];
        Side side = (std::rand() % 2 == 0) ? BUY : SELL;
        OrderType type = (std::rand() % 10 < 7) ? LIMIT : MARKET;
        int jitter = (std::rand() % 7) - 3;
        double px = roundToTick(a->price + jitter * a->tickSize, a->tickSize);
        int qty = 1 + (std::rand() % 15);
        submitOrder(a, side, type, px, qty, nextOrderId, seq, true);
    }

    auto end = std::chrono::steady_clock::now();
    double totalUs = std::chrono::duration<double, std::micro>(end - start).count();
    long long tradesAfter = 0;
    for (int i = 0; i < count; ++i) tradesAfter += assets[i].tradeCount;

    std::cout << "\n[BENCHMARK] Submitted " << totalOrders << " orders across " << count << " tickers in "
              << std::fixed << std::setprecision(2) << totalUs << " us ("
              << (totalUs / totalOrders) << " us/order avg) | New trades: "
              << (tradesAfter - tradesBefore) << '\n';
}

void watchLiveMarket(Asset* assets, int count, int ticks, int& nextOrderId, int& seq) {
    for (int t = 1; t <= ticks; ++t) {
        tickMarketPrices(assets, count);
        int idx = std::rand() % count;
        Side side = (std::rand() % 2 == 0) ? BUY : SELL;
        OrderType type = (std::rand() % 10 < 7) ? LIMIT : MARKET;
        int jitter = (std::rand() % 5) - 2;
        double px = roundToTick(assets[idx].price + jitter * assets[idx].tickSize, assets[idx].tickSize);
        int qty = 1 + (std::rand() % 10);
        submitOrder(&assets[idx], side, type, px, qty, nextOrderId, seq, true);

        std::cout << "\033[2J\033[H";
        std::cout << "Tick " << t << "/" << ticks << " (Press Ctrl+C to stop early)\n";
        printMarketOverview(assets, count);
        std::this_thread::sleep_for(std::chrono::milliseconds(450));
    }
}