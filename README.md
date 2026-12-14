# latinex_datafeed

A proof-of-concept market data and order gateway for Latinex. The `datafeed_server`
sits between the exchange's matching engine and the website's front end:

- It consumes the exchange's **ITCH** market data feed and maintains live order books.
- It serves that data to **WebSocket** clients that subscribe to it.
- It accepts orders from those clients and routes them to the exchange over **FIX**.
- It persists reference data, accounts, orders and price bars in **MySQL**.

```
latinex_exchange (matching engine)          latinex_website (front end)
   │  ITCH over SoupBinTCP :12001               ▲
   │  FIX (fix8)                                │ WebSocket :8100 (protobuf messages)
   ▼                                            │
          ┌──────── datafeed_server ────────────┘
          │  local order books, ticks, bars
          │  orders → risk module → FIX
          ▼
        MySQL (stocks, issuers, investors, accounts, orders, bars)
```

## Responsibilities

### Market data (ITCH)

`DatafeedServer` (`datafeed_server.cpp`) is a `SoupItchFeedClient` that connects to the
exchange's SoupBinTCP endpoint and handles each ITCH message type: add, execute,
cancel, delete, replace, trade, and others.

ITCH is order based, so the server tracks every live order (`ItchOrder`, keyed by order
reference number). Each order event updates a per-symbol `LocalBook` (`local_book.h`).
`LocalBook` does no matching: it keeps price levels for bids and asks and notifies
listeners of best bid/offer (BBO) changes and trades (ticks).

### Persistence

Ticks go onto a thread-safe queue (`ts_queue.h`). A background thread aggregates them
into daily OHLCV bars and writes them to MySQL. The `db/` directory has one class per
table. The tables use the Spanish names from Latinex's domain, for example:

| Table | Meaning |
|-------|---------|
| `valor` | security / stock |
| `emisor` | issuer (plus address, phone, email, board of directors) |
| `inversionista` | investor (plus identity, status, watchlist) |
| `miembro`, `representante` | exchange member, representative |
| `account`, `portfolio_entry` | investor accounts and positions |
| `order`, `order_history`, `order_status` | orders and their lifecycle |
| `bar`, `bar_length`, `tick` | price history |

### WebSocket API

The server listens for WebSocket connections on port **8100** (websocketpp). Each
connection is a `client_connection` (`client_connection.cpp`). Messages are protobuf
(`proto/*.proto`), tagged with a type byte defined in `message_type.h`:

| Type | Purpose |
|------|---------|
| `LOGIN`, `REGISTER` | authenticate or create an account |
| `SUBSCRIPTION` | subscribe to market data for a symbol |
| `TICK`, `BBO`, `L2`, `BAR` | market data pushed to subscribers |
| `STOCK`, `STOCK_LIST` | security details and the list of securities |
| `LIST`, `LIST_ADD`, `LIST_REMOVE` | lists such as the investor's watchlist |
| `ACCOUNT`, `SINGLE_ACCOUNT_UPDATE` | balances and portfolio positions |
| `ORDER`, `INDIVIDUAL_ORDER` | active orders and new order entry |

### Order routing (FIX)

A new order from a client is saved to the database, then passed to the `RiskModule`
(`risk_module.cpp`) for approval. Once approved, `DatafeedServer::send_order` sends it
to the exchange through `FixClient` (fix8). Execution reports from the exchange update
the order, its history, and the account's balance and positions in the database. The
changes are pushed to every client subscribed to that order or
account.

## Dependencies

- C++17, CMake
- [websocketpp](https://github.com/zaphoyd/websocketpp) (expected at `../websocketpp`)
- Boost (Asio), Protocol Buffers, ZeroMQ, POCO (Foundation, Net)
- [fix8](https://github.com/fix8/fix8)
- MySQL Connector/C++ (JDBC API)
- Git submodules: `latinex_exchange` (matching engine, ITCH/SoupBinTCP and FIX
  definitions), `latinex_website` (front end), `rapidjson`

The install paths for fix8, MySQL, ZeroMQ and POCO are hardcoded in `CMakeLists.txt`.
Adjust them for your machine.

## Building

```sh
git submodule update --init --recursive
mkdir build && cd build
cmake ..
make
```

## Running

`all.sh` starts or stops the whole demo stack:

```sh
./all.sh start     # exchange, datafeed, trade bot, website
./all.sh stop
./all.sh restart   # stop, clean logs, start
```

To run one component, use its own script: `exchange.sh`, `datafeed.sh` or
`trade_bot.sh`. The trade bot comes from `latinex_exchange` and creates trading
activity so that the feed has data to show. `datafeed_server` reads its FIX settings
from `test/myfix_client.xml`.

## Tests

The tests in `test/` use googletest:

- `local_book_tests.cpp`: order book and price conversion unit tests.
- `client_tests.cpp`: end-to-end WebSocket tests (lists, stock list, order
  placement) that use `datafeed_websocket_client`. They expect the exchange and
  datafeed to be running.

## Proof-of-concept limitations

- `RiskModule` is a placeholder. It approves every order automatically.
- Several SQL queries are built by string concatenation, and the WebSocket server
  does not use TLS. Neither is ready for production.
- Paths are hardcoded in `CMakeLists.txt`, `main.cpp` and the shell scripts.
- Bar persistence should move to a single-threaded service to prevent duplicate
  records (see the TODO in `DatafeedServer::save_bars`).
