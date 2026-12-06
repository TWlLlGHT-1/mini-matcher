#include "slot_pool.hpp"

int main(){
    {
        //容量为0得测试
        SlotPool pool{0};
        if (pool.try_acquire().has_value()) {
            return 1;
        }
        if (pool.release(0)) {
            return 1;
        }
    }
    {
        //容量为2
        SlotPool pool{2};
        const auto first_slot = pool.try_acquire();
        const auto second_slot = pool.try_acquire();
        if (pool.try_acquire().has_value()) {
            return 1;
        }
        if (!first_slot.has_value() || !second_slot.has_value()) {
            return 1;
        }
        if (first_slot.value() >= 2 || second_slot.value() >= 2 || first_slot == second_slot) {
            return 1;
        }

        if (!pool.release(first_slot.value())) {
            return 1;
        }
        if (pool.release(first_slot.value())) {
            return 1;
        }
        if (pool.release(2)) {
            return 1;
        }
        if (!pool.try_acquire().has_value()) {
            return 1;
        }
        if (pool.try_acquire().has_value()) {
            return 1;
        }
    }
    return 0;
}
