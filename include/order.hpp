#pragma once
#include <cstdint>
struct Order{
    std::uint64_t order_id;
    int price_ticks;
    std::uint64_t remaining_quantity;
};