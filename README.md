## captures the data from the Latinex ITCH feed

Responsibilities:
- persist data
- keep live books for subscribers

### Details

ITCH is order based. So when new info comes in, it does the order bookkeeping, which
in turn could update the book.

Websocket clients subscribe to things such as:
- Orders
- Ticks

