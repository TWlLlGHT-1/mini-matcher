#include "order_book.hpp"
#include "order_pool.hpp"

#include <tuple>
#include <stdexcept>
#include <iterator>
#include <limits>

OrderBook::OrderBook(std::size_t capacity)
    : order_pool_(capacity) {
    order_index_.reserve(capacity);
}

bool OrderBook::contains(OrderId order_id) const {
    return order_index_.find(order_id)!=order_index_.end();
}

void OrderBook::append(PriceLevel& level, SlotId slot){
    auto& node = order_pool_.at(slot);
    node.prev = level.tail;
    node.next = kInvalidSlot;
    if(level.head == kInvalidSlot){
        level.head = slot;
    }
    else{
        auto& prev_node = order_pool_.at(level.tail);
        prev_node.next = slot;
    }
    level.tail = slot;
    level.total_quantity += node.order.remaining_quantity;
    ++level.order_count;
}

void OrderBook::unlink(PriceLevel& level, SlotId slot){
    auto& node = order_pool_.at(slot);
    if (node.prev != kInvalidSlot) {
        order_pool_.at(node.prev).next = node.next;
    } 
    else {
        level.head = node.next;
    }
    if (node.next != kInvalidSlot) {
        order_pool_.at(node.next).prev = node.prev;
    } 
    else {
        level.tail = node.prev;
    }
    level.total_quantity -= node.order.remaining_quantity;
    --level.order_count;
}

void OrderBook::remove_resting(OrderIndex::iterator index_it){
    const auto& location = index_it->second;
    auto level_it = location.level;
    auto& level = level_it->second;
    if(level.order_count == 1){
        auto& levels = (location.side == Side::Buy)? bids_ : asks_;
        levels.erase(level_it);
    }
    else{
        unlink(level, location.slot);
    }
    order_pool_.remove(location.slot);
    order_index_.erase(index_it);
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

    const SlotId slot_id = *slot;
    const Price price = order.price_ticks;
    auto& levels = (side == Side::Buy) ? bids_ : asks_;

    auto level_it = levels.end();
    auto index_it = order_index_.end();
    bool created = false;
    bool inserted = false;

    try {
        std::tie(level_it, created)=levels.try_emplace(price);
        std::tie(index_it, inserted)=order_index_.emplace(order.order_id, OrderLocation{slot_id, side, level_it});
        if (!inserted) {
            if (created) {
                levels.erase(level_it);
            }

            order_pool_.remove(slot_id);
            return false;
        }
        if (order.remaining_quantity >
            std::numeric_limits<Quantity>::max() - level_it->second.total_quantity) {
            throw std::overflow_error("price level total quantity overflow");
        }
        append(level_it->second, slot_id);
    }catch(...){
        if (inserted) {
            order_index_.erase(index_it);
        }
        if (created) {
            levels.erase(level_it);
        }
        order_pool_.remove(slot_id);
        throw;
    }
    return true;
}

bool OrderBook::cancel(OrderId order_id) {
    auto index_it = order_index_.find(order_id);
    if (index_it == order_index_.end()) {
        return false;
    }
    remove_resting(index_it);
    return true;
}

std::optional<Order> OrderBook::best(Side side) const{
    if(side == Side::Buy){
        if(bids_.empty()){
            return std::nullopt;
        }
        auto best_level = bids_.rbegin();
        const SlotId slot = best_level->second.head;
        return order_pool_.at(slot).order;
    }
    else{
        if(asks_.empty()){
            return std::nullopt;
        }
        auto best_level = asks_.begin();
        const SlotId slot = best_level->second.head;
        return order_pool_.at(slot).order;
    }
}

bool OrderBook::consume_best(Side side, Quantity quantity) {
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

    auto& slot = best_level->second.head;
    auto& node = order_pool_.at(slot);

    const auto remaining=node.order.remaining_quantity;
    if(quantity > remaining){
        return false;
    }
    if (quantity < remaining) {
        node.order.remaining_quantity -= quantity;
        best_level->second.total_quantity -= quantity;
        return true;
    }
    auto index_it = order_index_.find(node.order.order_id);
    if (index_it == order_index_.end()) {
        throw std::logic_error("missing order index");
    }
    remove_resting(index_it);
    return true;
}