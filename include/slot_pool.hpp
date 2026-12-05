#pragma once
#include <cstddef>
#include <optional>
#include <vector>
class SlotPool{
    public:
        explicit SlotPool(std::size_t capacity);
        std::optional<std::size_t> try_acquire();
        bool release(std::size_t slot);
    private:
        std::vector<std::size_t> free_slots_;
        std::vector<unsigned char> in_use_;
};
