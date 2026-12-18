#include "order_book.hpp"
#include "order_pool.hpp"

#include <stdexcept>
#include <iterator>

OrderBook::OrderBook(std::size_t capacity)
    :order_pool_(capacity){};

bool OrderBook::contains(std::uint64_t order_id) const{
    for(auto level = bids_.begin(); level != bids_.end(); ++level){
        auto& slots =level->second;
        for(auto slot = slots.begin(); slot != slots.end(); ++slot){
            auto existing = order_pool_.get(*slot);
            if(!existing.has_value()){
                throw std::logic_error("order book references an empty or invalid slot");
            }
            if(existing.value().order_id == order_id){
                return true;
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
            if(existing.value().order_id == order_id){
                return true;
            }
        }
    }
    return false;
}

bool OrderBook::add_resting(Side side,Order order){
    if(order.remaining_quantity == 0){
        return false;
    }

    if(contains(order.order_id)){
        return false;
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

bool OrderBook::consume_best(Side side, std::uint64_t quantity){
    if(quantity == 0){
        return false;
    }
    auto& levels = (side == Side::Buy) ? bids_ : asks_;
    if(levels.empty()){
        return false;
    }

    const auto best_level=(side == Side::Buy)
        ? std::prev(levels.end())
        : levels.begin();

    auto& slots = best_level->second;
    if (slots.empty()) {
        throw std::logic_error("order book contains an empty price level");
    }

    const std::size_t slot_id = slots.front();
    const auto order = order_pool_.get(slot_id);
    if (!order.has_value()) {
        throw std::logic_error("order book references an empty or invalid slot");
    }

    const auto remaining=order->remaining_quantity;
    if(quantity > remaining){
        return false;
    }

    if (quantity < remaining) {
        if (!order_pool_.reduce_quantity(slot_id, quantity)) {
            throw std::logic_error("failed to reduce the best order");
        }
        return true;
    }
    if (!order_pool_.remove(slot_id)) {
        throw std::logic_error("failed to remove the filled order");
    }
    slots.pop_front();
    if (slots.empty()) {
        levels.erase(best_level);
    }
    return true;
}