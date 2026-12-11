#pragma once
#include <optional>
#include <cstddef>
#include <vector>
#include "slot_pool.hpp"
#include "order.hpp"
class OrderPool{
    public:
        explicit OrderPool(std::size_t capacity);
        std::optional<std::size_t> try_insert(Order order);
        std::optional<Order> get(std::size_t slot) const;
        bool remove(std::size_t slot);
        bool reduce_quantity(std::size_t slot, std::uint64_t quantity);
    private:
        std::vector<std::optional<Order>> orders_;
        SlotPool slots_;
};