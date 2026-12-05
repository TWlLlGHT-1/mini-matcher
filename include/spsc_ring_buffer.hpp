#pragma once 
#include <vector>
#include <cstddef>
#include <optional>

class SpscRingBuffer{
    public:
        explicit SpscRingBuffer(std::size_t capacity);
        bool try_push(int value);
        std::optional<int> try_pop();
    private:
        std::vector<int> buffer_;
        std::size_t read_index_{0};
        std::size_t write_index_{0};
};