#include "order_pool.hpp"

OrderPool::OrderPool(std::size_t capacity)
    :orders_(capacity),slots_(capacity){}

std::optional<std::size_t> OrderPool::try_insert(Order order){
    auto slot_id=slots_.try_acquire();
    if(!slot_id.has_value()){
        return std::nullopt;
    }
    orders_[slot_id.value()]=order;
    return slot_id;
}

std::optional<Order> OrderPool::get (std::size_t slot) const{
    if(slot>=orders_.size())return std::nullopt;
    return orders_[slot];
}

bool OrderPool::remove(std::size_t slot){
    if(slot>=orders_.size()){
        return false;
    }
    if(!orders_[slot].has_value()){
        return false;
    }
    if(!slots_.release(slot)){
        return false;
    }
    orders_[slot].reset();
    return true;
}