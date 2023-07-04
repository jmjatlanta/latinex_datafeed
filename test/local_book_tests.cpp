#include "../local_book.h"
#include "../latinex_exchange/src/latinex_config.h"

#include <gtest/gtest.h>
#include <limits>

class MyBBOListener : public BBOListener<int>
{
    public:
    MyBBOListener() {}
    void on_new_best_bid(const std::string& symbol, int bid) { best_bid = bid; }
    void on_new_best_ask(const std::string& symbol, int ask) { best_ask = ask; }
    int best_bid = 0.0;
    int best_ask = std::numeric_limits<int>::max();
};

TEST(LocalBookTests, count)
{
    LocalBook<int, int> book("INTL");
    MyBBOListener listener;
    book.add_bbo_listener(&listener);

    book.add_bid(100, 100);
    EXPECT_EQ(listener.best_bid, 100);
    EXPECT_EQ(listener.best_ask, std::numeric_limits<int>::max());

    book.add_bid(101, 100);
    EXPECT_EQ(listener.best_bid, 101);
    EXPECT_EQ(listener.best_ask, std::numeric_limits<int>::max());

    book.add_bid(100, 100); // adding below does not effect best bid
    EXPECT_EQ(listener.best_bid, 101);
    EXPECT_EQ(listener.best_ask, std::numeric_limits<int>::max());

    book.remove_bid(101, 50);
    EXPECT_EQ(listener.best_bid, 101);
    EXPECT_EQ(listener.best_ask, std::numeric_limits<int>::max());

    book.remove_bid(101, 50); // removing all at price level moves the bid down
    EXPECT_EQ(listener.best_bid, 100);
    EXPECT_EQ(listener.best_ask, std::numeric_limits<int>::max());

    book.add_ask(200, 100);
    EXPECT_EQ(listener.best_bid, 100);
    EXPECT_EQ(listener.best_ask, 200);
    
    book.add_ask(201, 100);
    EXPECT_EQ(listener.best_bid, 100);
    EXPECT_EQ(listener.best_ask, 200);

    book.remove_ask(200, 50);
    EXPECT_EQ(listener.best_bid, 100);
    EXPECT_EQ(listener.best_ask, 200);

    book.remove_ask(200, 50);
    EXPECT_EQ(listener.best_bid, 100);
    EXPECT_EQ(listener.best_ask, 201);
}

TEST(LocalBookTests, PriceAndBack)
{
    // the normal case
    long double d1 = 1.123456;
    Price p1 = to_price(d1);
    EXPECT_EQ(p1, 1123456);
    long double d2 = to_long_double(p1);
    EXPECT_EQ(d2, d1);
}

TEST(LocalBookTests, RoundUp)
{
    long double d1 = 1.9999996;
    Price p1 = to_price(d1);
    EXPECT_EQ(p1, 2000000);
    long double d2 = to_long_double(p1);
    EXPECT_EQ(d2, 2.0);
}

TEST(LocalBookTests, RoundDown)
{
    long double d1 = 1.9999994;
    Price p1 = to_price(d1);
    EXPECT_EQ(p1, 1999999);
    long double d2 = to_long_double(p1);
    EXPECT_EQ(d2, 1.999999);
}

TEST(LocalBookTests, StringTests)
{
    Balance bal = 0;
    EXPECT_EQ(balance_to_string(bal), "0.00");
    bal += 1;
    EXPECT_EQ(balance_to_string(bal), "0.01");
    bal += 10;
    EXPECT_EQ(balance_to_string(bal), "0.11");
    bal += 100;
    EXPECT_EQ(balance_to_string(bal), "1.11");
    bal += 1000;
    EXPECT_EQ(balance_to_string(bal), "11.11");
    bal += 10000;
    EXPECT_EQ(balance_to_string(bal), "111.11");
}
