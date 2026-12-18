#pragma once

#include "order.hpp"
#include "order_book.hpp"
#include "matching_rule.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

enum class CommandType {
    Add,
    Cancel
};

struct OrderCommand {
    CommandType type;
    Side side;
    std::uint64_t order_id;
    int price_ticks;
    std::uint64_t quantity;
};

struct TradeEvent {
    std::uint64_t maker_id;
    std::uint64_t taker_id;
    int price_ticks;
	std::uint64_t quantity;
};

class MatchingEngine {
    public:
        explicit MatchingEngine(std::size_t capacity);
        bool process(const OrderCommand& command,
            std::vector<TradeEvent>& trades);
        std::optional<Order> best(Side side) const;
    private:
        OrderBook book_;
};