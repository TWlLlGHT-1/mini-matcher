#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

using OrderId = std::uint64_t;
using SlotId = std::size_t;
using Price = std::int32_t;
using Quantity = std::uint64_t;

inline constexpr SlotId kInvalidSlot =
    std::numeric_limits<SlotId>::max();

struct Order {
    OrderId order_id;
    Price price_ticks;
    Quantity remaining_quantity;
};

struct OrderNode {
    Order order;
    SlotId prev = kInvalidSlot;
    SlotId next = kInvalidSlot;
};
