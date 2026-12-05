#include <cassert>
#include "slot_pool.hpp"

int main(){
    {
        //容量为0得测试
        SlotPool pool{0};
        assert(!pool.try_acquire().has_value());
        assert(!pool.release(0));
    }
    {
        //容量为2
        SlotPool pool{2};
        const auto first_slot = pool.try_acquire();
        const auto second_slot = pool.try_acquire();
        assert(!pool.try_acquire().has_value());
        assert(first_slot.has_value());
        assert(second_slot.has_value());
        assert(first_slot.value()<2);
        assert(second_slot.value()<2);
        assert(first_slot!=second_slot);
        bool released=pool.release(first_slot.value());
        assert(released);
        released=pool.release(first_slot.value());
        assert(!released);
        assert(!pool.release(2));
        assert(pool.try_acquire().has_value());
        assert(!pool.try_acquire().has_value());
    }
    return 0;
}