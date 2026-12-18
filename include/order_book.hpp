#pragma once
#include "order_pool.hpp"
#include "matching_rule.hpp"
#include "order.hpp"

#include <cstddef>
#include <deque>
#include <map>
#include <optional>
#include <cstdint>

using PriceLevels = std::map<int, std::deque<std::size_t>>;

class OrderBook{
    public:
        explicit OrderBook(std::size_t capacity);
        bool contains(std::uint64_t order_id) const;
        bool add_resting(Side side, Order order);
        std::optional<Order> best(Side side) const;
        bool cancel(std::uint64_t order_id);
        bool consume_best(Side side, std::uint64_t quantity);
    private:
    bool cancel_in_levels(PriceLevels& levels, std::uint64_t order_id);
        PriceLevels bids_;
        PriceLevels asks_;
        OrderPool order_pool_;
};