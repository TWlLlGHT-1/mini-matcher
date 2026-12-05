#include "slot_pool.hpp"

SlotPool::SlotPool(std::size_t capacity)
    :in_use_(capacity,0)
{
    free_slots_.reserve(capacity);

    for(std::size_t slot = 0; slot < capacity ; ++slot){
        free_slots_.push_back(slot);
    }
}

std::optional<std::size_t> SlotPool::try_acquire(){
    if(free_slots_.empty()){
        return std::nullopt;
    }
    const std::size_t slot = free_slots_.back();
    free_slots_.pop_back();
    in_use_[slot]=1;
    return slot;
}

bool SlotPool::release(std::size_t slot){
    if(slot>=in_use_.size() || !in_use_[slot]){
        return false;
    }
    in_use_[slot]=0;
    free_slots_.push_back(slot);
    return true;
}