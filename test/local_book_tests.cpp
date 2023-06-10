#include <gtest/gtest.h>
#include "../local_book.h"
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

