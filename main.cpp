#include "market.h"

#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <string>

int main() {
    std::srand(static_cast<unsigned int>(std::time(0)));

    // 'static' puts the big array in global memory, not on the (small) stack.
    static Asset market[NUM_ASSETS] = {
        // Top 5 Commodities
        {"GOLD",   "COMMODITY", 3747.00, 3747.00, 0.50, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"WTI",    "COMMODITY",   82.26,   82.26, 0.05, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"BRENT",  "COMMODITY",   85.40,   85.40, 0.05, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"NATGAS", "COMMODITY",    3.45,    3.45, 0.01, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"COPPER", "COMMODITY",    4.65,    4.65, 0.01, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},

        // Top 5 Cryptos
        {"BTC",    "CRYPTO",   46408.95, 46408.95, 5.00, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"ETH",    "CRYPTO",    1431.27,  1431.27, 0.50, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"BNB",    "CRYPTO",     459.10,   459.10, 0.25, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"XRP",    "CRYPTO",       0.77,     0.77, 0.01, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"SOL",    "CRYPTO",      61.25,    61.25, 0.05, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},

        // Top 5 Stocks
        {"AAPL",   "STOCK",      345.87,   345.87, 0.10, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"MSFT",   "STOCK",      450.00,   450.00, 0.10, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"NVDA",   "STOCK",      138.81,   138.81, 0.05, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"GOOGL",  "STOCK",      285.39,   285.39, 0.10, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"AMZN",   "STOCK",      254.52,   254.52, 0.10, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},

        // Top 5 Indices
        {"SPX",    "INDEX",     6000.00,  6000.00, 0.50, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"NDX",    "INDEX",    21250.00, 21250.00, 1.00, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"DJI",    "INDEX",    44100.00, 44100.00, 1.00, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"FTSE",   "INDEX",     8280.00,  8280.00, 0.50, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0},
        {"DAX",    "INDEX",    19850.00, 19850.00, 0.50, {}, 0, {}, 0, {}, 0, 0, 0.0, 0.0}
    };

    int nextOrderId = 1;
    int seq = 0;
    seedInitialBook(market, NUM_ASSETS, nextOrderId, seq);

    int activeIdx = 5; // Default to BTC
    int choice = 0;

    do {
        std::cout << "\n=== LOW-LATENCY MULTI-ASSET ENGINE | Active: " << market[activeIdx].symbol
                  << " (" << std::fixed << std::setprecision(2) << market[activeIdx].price << ") ===\n";
        std::cout << "1. Show 20-Ticker Live Board\n";
        std::cout << "2. Select Ticker & View Order Book / Stats\n";
        std::cout << "3. Submit Order on Active Ticker\n";
        std::cout << "4. Cancel Order by ID on Active Ticker\n";
        std::cout << "5. Live Watch Mode (Auto-Ticking Market)\n";
        std::cout << "6. Run 25,000-Order Latency Benchmark\n";
        std::cout << "7. Exit\n";
        std::cout << "Choice: ";

        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;   // input closed: stop instead of looping forever
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "Enter a valid number.\n";
            continue;
        }

        if (choice == 1) {
            printMarketOverview(market, NUM_ASSETS);
        } else if (choice == 2) {
            std::string sym;
            std::cout << "Enter ticker (e.g. BTC, AAPL, GOLD, SPX): ";
            std::cin >> sym;
            int idx = findAssetIndex(market, NUM_ASSETS, sym);
            if (idx == -1) {
                std::cout << "Ticker not found.\n";
            } else {
                activeIdx = idx;
                printBookAndStats(&market[activeIdx]);
            }
        } else if (choice == 3) {
            std::string sym, sideStr, typeStr;
            int qty = 0;
            double price = 0.0;

            std::cout << "Ticker (or '.' for " << market[activeIdx].symbol << "): ";
            std::cin >> sym;
            if (sym != ".") {
                int idx = findAssetIndex(market, NUM_ASSETS, sym);
                if (idx == -1) {
                    std::cout << "Ticker not found.\n";
                    continue;
                }
                activeIdx = idx;
            }

            std::cout << "Side (BUY / SELL): ";
            std::cin >> sideStr;
            sideStr = toUpperCopy(sideStr);
            if (sideStr != "BUY" && sideStr != "SELL") {
                std::cout << "Side must be BUY or SELL.\n";
                continue;
            }

            std::cout << "Type (LIMIT / MARKET): ";
            std::cin >> typeStr;
            typeStr = toUpperCopy(typeStr);
            if (typeStr != "LIMIT" && typeStr != "MARKET") {
                std::cout << "Type must be LIMIT or MARKET.\n";
                continue;
            }

            std::cout << "Quantity: ";
            if (!(std::cin >> qty) || qty <= 0) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout << "Quantity must be > 0.\n";
                continue;
            }

            Side s = (sideStr == "SELL") ? SELL : BUY;
            OrderType t = (typeStr == "MARKET") ? MARKET : LIMIT;

            if (t == LIMIT) {
                std::cout << "Limit Price: ";
                if (!(std::cin >> price) || price <= 0.0) {
                    std::cin.clear();
                    std::cin.ignore(10000, '\n');
                    std::cout << "Limit price must be > 0.\n";
                    continue;
                }
            }

            submitOrder(&market[activeIdx], s, t, price, qty, nextOrderId, seq, false);
        } else if (choice == 4) {
            int oid = 0;
            std::cout << "Order ID to cancel on " << market[activeIdx].symbol << ": ";
            if (!(std::cin >> oid)) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout << "Enter a valid order ID.\n";
            } else if (cancelOrder(&market[activeIdx], oid)) {
                std::cout << "Cancelled order #" << oid << ".\n";
            } else {
                std::cout << "Order #" << oid << " not found in active book.\n";
            }
        } else if (choice == 5) {
            int ticks = 25;
            std::cout << "Number of live ticks (e.g. 25): ";
            if (!(std::cin >> ticks) || ticks <= 0 || ticks > 500) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                ticks = 25;
            }
            watchLiveMarket(market, NUM_ASSETS, ticks, nextOrderId, seq);
        } else if (choice == 6) {
            runStressBurst(market, NUM_ASSETS, 25000, nextOrderId, seq);
        } else if (choice == 7) {
            std::cout << "Exiting.\n";
        } else {
            std::cout << "Invalid menu option.\n";
        }
    } while (choice != 7);

    return 0;
}