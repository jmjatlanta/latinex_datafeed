#pragma once
#include "db/order.h"
#include <cstdint>
#include <memory>

class OrderListener
{
    public:
    virtual void onOrderUpdate(std::shared_ptr<Order> order) = 0;
};