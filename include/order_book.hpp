#pragma once
#include "order_pool.hpp"
#include "matching_rule.hpp"
#include "order.hpp"

#include <cstddef>
#include <map>
#include <optional>
#include <unordered_map>

struct PriceLevel {
    SlotId head = kInvalidSlot;
    SlotId tail = kInvalidSlot;
    Quantity total_quantity = 0;
    std::size_t order_count = 0;
};

using PriceLevels = std::map<Price, PriceLevel>;

struct OrderLocation {
    SlotId slot;
    Side side;
    PriceLevels::iterator level;
};

class OrderBook{
    public:
        explicit OrderBook(std::size_t capacity);

        OrderBook(const OrderBook&) = delete;
        OrderBook& operator=(const OrderBook&) = delete;

        bool contains(OrderId id) const;
        bool add_resting(Side side, Order order);
        bool cancel(OrderId id);
        bool consume_best(Side side, Quantity quantity);
        std::optional<Order> best(Side side) const;

    private:
        using OrderIndex = std::unordered_map<OrderId, OrderLocation>;
        void append(PriceLevel& level, SlotId slot);
        void unlink(PriceLevel& level, SlotId slot);
        void remove_resting(OrderIndex::iterator index_it);
        PriceLevels bids_;
        PriceLevels asks_;
        std::unordered_map<OrderId, OrderLocation> order_index_;
        OrderPool order_pool_;
};