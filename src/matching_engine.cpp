#include "matching_engine.hpp"

#include <stdexcept>
#include <algorithm>

MatchingEngine::MatchingEngine(std::size_t capacity)
    :book_(capacity){}

std::optional<Order> MatchingEngine::best(Side side) const{
    return book_.best(side);
}

bool MatchingEngine::process(
    const OrderCommand& command,
    std::vector<TradeEvent>& trades)
{
    trades.clear();
    if(command.type == CommandType::Cancel){
       return book_.cancel(command.order_id);
    }
    if (command.quantity == 0 || command.price_ticks <= 0) {
        return false;
    }
    if(book_.contains(command.order_id)){
        return false;
    }
    std::uint64_t remaining=command.quantity;
    const Side opposite_side =
    command.side == Side::Buy ? Side::Sell : Side::Buy;
    while(remaining > 0){
        const auto best_order = best(opposite_side);
        if(!best_order.has_value() || 
           !can_cross(command.side ,
                      command.price_ticks ,
                      best_order->price_ticks)){
            Order resting_order={command.order_id,command.price_ticks,remaining};
            return book_.add_resting(command.side, resting_order);
        }
        const auto trade_quantity =
            std::min(remaining, best_order->remaining_quantity);
        if (!book_.consume_best(opposite_side, trade_quantity)) {
            throw std::logic_error("failed to consume best order");
        }
        trades.push_back({
            best_order->order_id,
            command.order_id,
            best_order->price_ticks,
            trade_quantity
        });
        remaining -= trade_quantity;
    }
    return true;
}