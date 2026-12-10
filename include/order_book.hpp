#pragma once
#include "order_pool.hpp"
#include <cstddef>
#include <deque>
#include <map>
#include <optional>

#include "matching_rule.hpp"
#include "order.hpp"

class OrderBook{
    public:
        explicit OrderBook(std::size_t capacity);
        bool add_resting(Side side, Order order);
        std::optional<Order> best(Side side) const;
    private:
        std::map<int, std::deque<std::size_t>> bids_;
        std::map<int, std::deque<std::size_t>> asks_;
        OrderPool order_pool_;
};