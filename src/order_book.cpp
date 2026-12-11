#include "order_book.hpp"
#include "order_pool.hpp"

#include <stdexcept>

OrderBook::OrderBook(std::size_t capacity)
    :order_pool_(capacity){};

bool OrderBook::add_resting(Side side,Order order){
    for(auto level = bids_.begin(); level != bids_.end(); ++level){
        auto& slots =level->second;
        for(auto slot = slots.begin(); slot != slots.end(); ++slot){
            auto existing = order_pool_.get(*slot);
            if(!existing.has_value()){
                throw std::logic_error("order book references an empty or invalid slot");
            }
            if(existing.value().order_id == order.order_id){
                return false;
            }
        }
    }

    for(auto level = asks_.begin(); level != asks_.end(); ++level){
        auto& slots =level->second;
        for(auto slot = slots.begin(); slot != slots.end(); ++slot){
            auto existing = order_pool_.get(*slot);
            if(!existing.has_value()){
                throw std::logic_error("order book references an empty or invalid slot");
            }
            if(existing.value().order_id == order.order_id){
                return false;
            }
        }
    }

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

bool OrderBook::cancel_in_levels(PriceLevels& levels, std::uint64_t order_id){
    for(auto level = levels.begin(); level != levels.end(); ++level){
        auto& slots =level->second;
        for(auto slot_it = slots.begin(); slot_it != slots.end(); ++slot_it){
            auto order = order_pool_.get(*slot_it);
            if(!order.has_value()){
                throw std::logic_error("order book references an empty or invalid slot");
            }
            if(order.value().order_id == order_id){
                const std::size_t slot_id = *slot_it;
                if(!order_pool_.remove(slot_id)){
                    throw std::logic_error("order book references an empty or invalid slot");
                }
                slots.erase(slot_it);
                if(slots.empty()){
                    levels.erase(level);
                }
                return true;
            }
        }
    }
    return false;
}

bool OrderBook::cancel(std::uint64_t order_id){
    return cancel_in_levels(bids_, order_id) ||
        cancel_in_levels(asks_, order_id);
}
