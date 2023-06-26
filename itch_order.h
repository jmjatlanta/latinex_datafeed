#pragma once

/***
 * A class that can keep up with orders coming in from ITCH
 */
class ItchOrder
{
public:
    ItchOrder(const itch::add_order &in, LatinexBook &bk) : book(bk)
    {
        stock = in.get_string(itch::add_order::STOCK);
        is_buy_ = in.get_string(itch::add_order::BUY_SELL_INDICATOR) == "B";
        shares = in.get_int(itch::add_order::SHARES);
        price = from_itch_price(in.get_int(itch::add_order::PRICE));
        order_reference_number = in.get_int(itch::add_order::ORDER_REFERENCE_NUMBER);
        if (is_buy_)
            book.add_bid(price, shares);
        else
            book.add_ask(price, shares);
        remaining_shares = shares;
    }
    ItchOrder(const itch::add_order_with_mpid &in, LatinexBook &bk) : book(bk)
    {
        stock = in.get_string(itch::add_order_with_mpid::STOCK);
        is_buy_ = in.get_string(itch::add_order_with_mpid::BUY_SELL_INDICATOR) == "B";
        shares = in.get_int(itch::add_order_with_mpid::SHARES);
        price = from_itch_price(in.get_int(itch::add_order_with_mpid::PRICE));
        order_reference_number = in.get_int(itch::add_order_with_mpid::ORDER_REFERENCE_NUMBER);
        if (is_buy_)
            book.add_bid(price, shares);
        else
            book.add_ask(price, shares);
        remaining_shares = shares;
    }
    ItchOrder(const itch::order_replace &in, const ItchOrder &old, LatinexBook &bk) : book(bk)
    {
        stock = old.get_stock();
        is_buy_ = old.is_buy();
        shares = in.get_int(itch::order_replace::SHARES);
        price = from_itch_price(in.get_int(itch::order_replace::PRICE));
        order_reference_number = in.get_int(itch::order_replace::NEW_ORDER_REFERENCE_NUMBER);
        remaining_shares = shares;
    }
    void onOrderExecuted(const itch::order_executed &in)
    {
        uint32_t executed_shares = in.get_int(itch::order_executed::EXECUTED_SHARES);
        if (remaining_shares >= executed_shares)
        {
            if (is_buy_)
                book.remove_bid(price, executed_shares);
            else
                book.remove_ask(price, executed_shares);
            remaining_shares -= executed_shares;
        }
    }
    void onOrderExecutedWithPrice(const itch::order_executed_with_price &in)
    {
        uint32_t executed_shares = in.get_int(itch::order_executed_with_price::EXECUTED_SHARES);
        if (remaining_shares >= executed_shares)
        {
            if (is_buy_)
                book.remove_bid(price, executed_shares);
            else
                book.remove_ask(price, executed_shares);
            remaining_shares -= executed_shares;
        }
    }
    void onOrderCancel(const itch::order_cancel &in)
    {
        uint32_t cancelled_shares = in.get_int(itch::order_cancel::CANCELLED_SHARES);
        if (cancelled_shares > remaining_shares) // sanity check
            cancelled_shares = remaining_shares;
        if (is_buy_)
            book.remove_bid(price, cancelled_shares);
        else
            book.remove_ask(price, cancelled_shares);
        remaining_shares -= cancelled_shares;
    }
    void onOrderDelete(const itch::order_delete &in)
    {
        if (is_buy_)
            book.remove_bid(price, remaining_shares);
        else
            book.remove_ask(price, remaining_shares);
        remaining_shares = 0;
    }
    void onOrderReplace(const itch::order_replace &in)
    {
        // remove remaining shares from book
        if (is_buy_)
            book.remove_bid(price, remaining_shares);
        else
            book.remove_ask(price, remaining_shares);
        remaining_shares = 0;
    }

    std::string get_stock() const { return stock; }
    bool is_buy() const { return is_buy_; }
    uint32_t get_shares() const { return shares; }
    int64_t get_price() const { return price; }
    uint64_t get_order_reference_number() const { return order_reference_number; }
    bool has_remaining() const { return remaining_shares > 0; }
    LatinexBook &get_book() const { return book; }

private:
    std::string stock = "";
    bool is_buy_ = false;
    uint32_t shares = 0;
    int64_t price = 0;
    uint64_t order_reference_number = 0;
    uint32_t remaining_shares = 0;
    LatinexBook &book;
};