#pragma once
#include <optional>
#include <cstddef>
#include <vector>
#include "slot_pool.hpp"
#include "order.hpp"

class OrderPool{
    public:
        explicit OrderPool(std::size_t capacity);
        std::optional<SlotId> try_insert(Order order);
        OrderNode& at(SlotId slot);
        const OrderNode& at(SlotId slot) const;
        bool remove(SlotId slot);
        
    private:
        std::vector<std::optional<OrderNode>> nodes_;
        SlotPool slots_;
};