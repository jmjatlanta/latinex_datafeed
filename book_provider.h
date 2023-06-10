#pragma once
#include "local_book.h"
#include <cstdint>
#include <string>

typedef LocalBook<uint32_t, uint32_t> LatinexBook;

class BookProvider
{
    public:
    virtual LatinexBook& get_book(const std::string& ticker) = 0;
};
