#pragma once
#include "db/account.h"
#include <memory>

class AccountListener
{
    public:
    virtual void onAccountUpdate(std::shared_ptr<Account> dbAccount) = 0;
};
