#include "spsc_ring_buffer.hpp"
#include <limits>
#include <stdexcept>

namespace {
    std::size_t checked_buffer_size(std::size_t capacity){
        if (capacity == std::numeric_limits<std::size_t>::max()) {
            throw std::length_error("ring buffer capacity is too large");
        }
        return capacity + 1;
    }
}

SpscRingBuffer::SpscRingBuffer(std::size_t capacity)
    : buffer_(checked_buffer_size(capacity)){}

bool SpscRingBuffer::try_push(int value){
    const auto write_index = write_index_.load(std::memory_order_relaxed);
    const std::size_t next_write_index=(write_index + 1) % buffer_.size();
    const auto read_index=read_index_.load(std::memory_order_acquire);
    if(read_index==next_write_index){
        return false;
    }
    buffer_[write_index]=value;
    write_index_.store(next_write_index,std::memory_order_release);
    return true;
}

std::optional<int> SpscRingBuffer::try_pop(){
    const auto write_index=write_index_.load(std::memory_order_acquire);
    const auto read_index=read_index_.load(std::memory_order_relaxed);
    if(read_index==write_index){
        return std::nullopt;
    }
    const int value=buffer_[read_index];
    read_index_.store((read_index + 1)%buffer_.size(),std::memory_order_release);
    return value;
}