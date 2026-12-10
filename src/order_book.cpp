#include "order_book.hpp"
#include "order_pool.hpp"

OrderBook::OrderBook(std::size_t capacity)
    :order_pool_(capacity){};

bool OrderBook::add_resting(Side side,Order order){
    auto slot = order_pool_.try_insert(order);
    if(!slot.has_value()){
        return false;
    }
    const std::size_t slot_id = slot.value();
    const int price = order.price_ticks;
    auto& levels = (side == Side::Buy) ? bids_ : asks_;

    try {
        levels[price].push_back(slot_id);
    } catch (...) {
        order_pool_.remove(slot_id);
        const auto level = levels.find(price);
        if (level != levels.end() && level->second.empty()) {
            levels.erase(level);
        }
        throw;
    }
    return true;
    
}

std::optional<Order> OrderBook::best(Side side) const{
    if(side == Side::Buy){
        if(bids_.empty()){
            return std::nullopt;
        }
        auto best_level = bids_.rbegin();
        const std::size_t slot = best_level->second.front();
        return order_pool_.get(slot);
    }
    else{
        if(asks_.empty()){
            return std::nullopt;
        }
        auto best_level = asks_.begin();
        const std::size_t slot = best_level->second.front();
        return order_pool_.get(slot);
    }
}