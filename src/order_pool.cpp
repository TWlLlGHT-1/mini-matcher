#include "order_pool.hpp"

#include <stdexcept>

OrderPool::OrderPool(SlotId capacity)
    :nodes_(capacity),slots_(capacity){}

std::optional<SlotId> OrderPool::try_insert(Order order){
    auto slot_id=slots_.try_acquire();
    if(!slot_id.has_value()){
        return std::nullopt;
    }
    nodes_[*slot_id] = OrderNode{order};
    return slot_id;
}

OrderNode& OrderPool::at(SlotId slot) {
    auto& node = nodes_.at(slot);
    if (!node) {
        throw std::logic_error("empty slot");
    }
    return *nodes_[slot];
}

const OrderNode& OrderPool::at(SlotId slot) const {
    auto& node = nodes_.at(slot);
    if (!node) {
        throw std::logic_error("empty slot");
    }
    return *nodes_[slot];
}

bool OrderPool::remove(SlotId slot){
    if(slot>=nodes_.size()){
        return false;
    }
    if(!nodes_[slot].has_value()){
        return false;
    }
    if(!slots_.release(slot)){
        return false;
    }
    nodes_[slot].reset();
    return true;
}
