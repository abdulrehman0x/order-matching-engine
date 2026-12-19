# Order Matching Engine

A low-latency, multi-asset order matching engine written in C++ as a first-semester Programming Fundamentals capstone project. It simulates a live market with 20 tickers (commodities, crypto, stocks, indices), matches buy and sell orders using price-time priority, and benchmarks its own latency.

Built with beginner-level C++ only: structs, arrays, functions, and loops. No classes, no STL containers, no dynamic memory.

## Features

- 20 tickers across 4 categories: GOLD, WTI, BRENT, NATGAS, COPPER, BTC, ETH, BNB, XRP, SOL, AAPL, MSFT, NVDA, GOOGL, AMZN, SPX, NDX, DJI, FTSE, DAX
- LIMIT and MARKET orders, BUY and SELL
- Price-time priority matching (best price first, then oldest order first)
- Cancel orders by ID
- Per-ticker stats: last price, volume, VWAP, spread, recent trades
- Live watch mode with an auto-updating market board
- Built-in 25,000-order latency benchmark

## How it works

Each ticker has two sorted arrays: one for bids and one for asks.

- Bids are sorted low to high and asks high to low, so the **best price is always the last element**.
- Matching takes the last element, and removing a filled order is just `--count`, with no array shifting.
- New orders are inserted by scanning from the best end, so only a few elements move.
- Trade history is a circular buffer, so it never overflows.
- The latency timer stops before any printing, so it measures matching only.

### Order flow

GitHub renders this diagram automatically.

```mermaid
flowchart TD
    A[Menu: submit order<br/>main.cpp] --> B[submitOrder<br/>build order, start timer]
    B --> C{matchOrder<br/>crosses the best price?}
    C -- yes --> D[Fill + recordTrade<br/>take best order, --count]
    D --> C
    C -- no, or qty left --> E[insertIntoBook<br/>rest leftover LIMIT qty]
    E --> F[Stop timer<br/>save lastLatencyUs]
    F --> G[Print fills and result<br/>display.cpp]
```

### Order book layout

The best price is always the **last** array element, so a fill only needs `--count`.

```
asks[]  (high -> low)   46850  46840  46830  46810  [46795]  <- best ask
bids[]  (low -> high)   46720  46725  46735  46770  [46780]  <- best bid
                        index 0 ------------------> last
```

## Project structure

| File | Purpose |
|---|---|
| `market.h` | Constants, structs (`Order`, `Trade`, `Asset`), function declarations |
| `engine.cpp` | Matching engine: insert, match, submit, cancel |
| `simulator.cpp` | Price ticking, initial book seeding, live watch, benchmark |
| `display.cpp` | Market board and order book printing |
| `main.cpp` | Menu and user input |

## Build and run

Requires a C++11 compiler (g++ recommended).

```
g++ -std=c++11 -O2 -Wall -Wextra *.cpp -o engine
./engine          # Windows: engine.exe
```

Always build with `-O2` before running the benchmark. Without it, the latency numbers are not meaningful.

## Menu

1. Show the 20-ticker live board
2. Select a ticker and view its order book and stats
3. Submit an order on the active ticker
4. Cancel an order by ID
5. Live watch mode (auto-ticking market)
6. Run the 25,000-order latency benchmark
7. Exit

## Limitations and future work

- Prices are stored as `double`. A production engine would use integer ticks for exact comparison and faster math.
- Order books are fixed-size arrays (256 orders per side).
- Single-threaded, with no networking and no persistence.
- The simulated price walk is independent of the order book.

## Team

- Abdul Rehman
- Muhammad Kaif Amjad
- Muhammad Aqil
- Abdul Wahab
- Sadaf Iftikhar

