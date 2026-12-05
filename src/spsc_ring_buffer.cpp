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
    const std::size_t next_write_index=(write_index_ + 1) % buffer_.size();
    if(read_index_==next_write_index){
        return false;
    }
    buffer_[write_index_]=value;
    write_index_=next_write_index;
    return true;
}

std::optional<int> SpscRingBuffer::try_pop(){
    if(read_index_==write_index_){
        return std::nullopt;
    }
    const int value=buffer_[read_index_];
    read_index_=(read_index_+1)%buffer_.size();
    return value;
}